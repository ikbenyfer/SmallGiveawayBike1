/* v7.4.0 REAL NL: werken als taxichauffeur of buschauffeur (echte lijnen met haltes) in Heemskerk en Beverwijk,
 * en vanaf Schiphol een vlucht door Europa. Ook de trein tussen Station Beverwijk en Schiphol.
 * Alles zonder OpenGL; de frontend opent het buslijn-menu (g->busMenu) en voert treinreizen uit (g->travelReq). */
#ifndef SGB_NLJOBS_H
#define SGB_NLJOBS_H

#include "game.h"
#include "nlbus.h"

enum { JOB_NONE = 0, JOB_TAXI, JOB_BUS, JOB_FLIGHT };
enum { VSP_NONE = 0, VSP_TAXI = 1, VSP_BUS = 2, VSP_PLANE = 3 };

/* Europakaart (moet gelijk zijn aan tools/build_eu_map.py): de afbeelding beslaat deze lengte- en breedtegraden */
#define EU_LON_MIN (-11.0f)
#define EU_LON_MAX 31.0f
#define EU_LAT_MIN 35.0f
#define EU_LAT_MAX 61.0f
#define EU_LON0 4.76f        /* Schiphol: (0,0) van de Europakaart */
#define EU_LAT0 52.31f
#define EU_KX 715.5f         /* spelmeters per lengtegraad (1 spelmeter = 100 m) */
#define EU_KZ 1105.7f        /* spelmeters per breedtegraad */
#define EU_SCALE 100.0f

/* RD-coordinaten */
#define NL_SCHIPHOL_RX 112370.0   /* Schiphol Plaza (Aankomstpassage) */
#define NL_SCHIPHOL_RY 480355.0
#define NL_BEVSTATION_RX 105150.0
#define NL_BEVSTATION_RY 499190.0

typedef struct { float x, z, r, h; float cr, cg, cb; int sky; } NLMarker;

/* na game_init in REAL NL: taxi (veh 2), bus (veh 3) en vliegtuig (veh 4) klaarzetten */
void nlj_setup(Game *g);
void nlj_update(Game *g, const Input *in, float dt);
void nlj_enter(Game *g, int veh);
void nlj_exit(Game *g);
int nlj_can_exit(Game *g);              /* 0 = uitstappen mag nu niet (in de lucht boven Europa) */
void nlj_bus_start(Game *g, int line);   /* lijn kiezen (uit het menu), -1 = geen */
void nlj_bus_cancel(Game *g);
int nlj_targets(const Game *g, V3 *out, int max);
int nlj_markers(const Game *g, NLMarker *out, int max);
/* na een treinreis of bij het starten op Schiphol: het vliegtuig bij de speler zetten */
void nlj_arrived(Game *g, float roadX, float roadZ, float roadH);
void nlj_place_plane(Game *g, float x, float z, float h);
int nlj_at_schiphol(const Game *g);
void nlj_rd_to_world(const Game *g, double rx, double ry, float *x, float *z);
/* boven Europa: textuurcoordinaten van een wereldpunt op de Europakaart */
void nlj_eu_uv(const Game *g, float x, float z, float *u, float *v);
void nlj_eu_corners(const Game *g, float *x0, float *z0, float *x1, float *z1);
float nlj_plane_speed(const Game *g);
float nlj_plane_ceiling(const Game *g);

#endif
