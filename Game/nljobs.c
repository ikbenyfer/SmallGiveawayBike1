/* v7.4.0 REAL NL: taxi, bus (echte lijnen, mensen stappen in en uit), trein naar Schiphol en een vlucht door Europa.
 * Zie nljobs.h. Passagiers zijn gewone voetgangers (g->ped[0..15]); in REAL NL lopen er verder geen voetgangers. */
#include "nljobs.h"
#include "models.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define PAX_SLOTS (MAX_PED - MAX_COPS)
#define MAX_STOPS 160
#define EU_RING 150.0f      /* spelmeters (= 15 km) */

typedef struct { const char *name; float x, z; } JStop;
static JStop S[MAX_STOPS];
static int nS = -1;

typedef struct { const char *name; float lat, lon; } City;
static const City ROUTE[] = {
    {"BRUSSEL", 50.85f, 4.35f}, {"PARIJS", 48.86f, 2.35f}, {"MADRID", 40.42f, -3.70f}, {"ROME", 41.90f, 12.50f},
    {"WENEN", 48.21f, 16.37f}, {"BERLIJN", 52.52f, 13.40f}, {"KOPENHAGEN", 55.68f, 12.57f}, {"SCHIPHOL", 52.31f, 4.76f},
};
#define NROUTE ((int)(sizeof(ROUTE) / sizeof(ROUTE[0])))

/* ------------------------------------------------------------------ hulpjes */

void nlj_rd_to_world(const Game *g, double rx, double ry, float *x, float *z) {
    *x = (float)(rx - g->nlOx);
    *z = (float)(g->nlOy - ry);
}

static float d2(float ax, float az, float bx, float bz) { return (ax - bx) * (ax - bx) + (az - bz) * (az - bz); }

static Vehicle *pveh(Game *g) { return g->p.veh >= 0 ? &g->veh[g->p.veh] : NULL; }

static void pos_of_player(const Game *g, float *x, float *z) {
    if (g->p.veh >= 0) { *x = g->veh[g->p.veh].x; *z = g->veh[g->p.veh].z; }
    else { *x = g->p.x; *z = g->p.z; }
}

static void build_stops(Game *g) {
    int l, k, j;
    nS = 0;
    for (l = 0; l < NL_BUS_NLINES; l++) {
        const NLBusLine *L = &NL_BUS_LINES[l];
        for (k = 0; k < L->n && nS < MAX_STOPS; k++) {
            float x, z;
            int dup = 0;
            nlj_rd_to_world(g, L->stops[k].rx, L->stops[k].ry, &x, &z);
            for (j = 0; j < nS; j++) if (d2(S[j].x, S[j].z, x, z) < 60.0f * 60.0f) { dup = 1; break; }
            if (dup) continue;
            S[nS].name = L->stops[k].name; S[nS].x = x; S[nS].z = z;
            nS++;
        }
    }
}

static float eu_x(float lon) { return (lon - EU_LON0) * EU_KX; }
static float eu_z(float lat) { return -(lat - EU_LAT0) * EU_KZ; }

static void city_pos(const Game *g, int i, float *x, float *z) {
    *x = g->euOx + eu_x(ROUTE[i].lon);
    *z = g->euOz + eu_z(ROUTE[i].lat);
}

void nlj_eu_uv(const Game *g, float x, float z, float *u, float *v) {
    float lon = EU_LON0 + (x - g->euOx) / EU_KX, lat = EU_LAT0 - (z - g->euOz) / EU_KZ;
    *u = (lon - EU_LON_MIN) / (EU_LON_MAX - EU_LON_MIN);
    *v = (EU_LAT_MAX - lat) / (EU_LAT_MAX - EU_LAT_MIN);
}

void nlj_eu_corners(const Game *g, float *x0, float *z0, float *x1, float *z1) {
    *x0 = g->euOx + eu_x(EU_LON_MIN); *x1 = g->euOx + eu_x(EU_LON_MAX);
    *z0 = g->euOz + eu_z(EU_LAT_MAX); *z1 = g->euOz + eu_z(EU_LAT_MIN);
}

float nlj_plane_speed(const Game *g) { return g->eu ? 160.0f : 70.0f; }
float nlj_plane_ceiling(const Game *g) { return g->eu ? 900.0f : 420.0f; }

int nlj_at_schiphol(const Game *g) {
    float x, z, px, pz;
    nlj_rd_to_world(g, NL_SCHIPHOL_RX, NL_SCHIPHOL_RY, &x, &z);
    pos_of_player(g, &px, &pz);
    return d2(px, pz, x, z) < 1800.0f * 1800.0f;
}

static void fmt_dist(char *b, int n, float m) {
    if (m >= 1000.0f) snprintf(b, n, "%.1f km", m / 1000.0f);
    else snprintf(b, n, "%.0f m", m);
}

/* ------------------------------------------------------------------ passagiers */

static int pax_spawn(Game *g, float x, float z, int role, float tx, float tz, float delay) {
    int i;
    for (i = 0; i < PAX_SLOTS; i++) {
        Ped *p = &g->ped[i];
        if (p->active) continue;
        memset(p, 0, sizeof(*p));
        p->active = 1;
        p->variant = rng_int(&g->rng, CHAR_VARIANTS - 1);   /* geen agent (COP_VARIANT is de laatste) */
        p->x = x; p->z = z; p->y = world_ground_y(g->w, x, z);
        p->nlrole = role; p->ntx = tx; p->ntz = tz;
        p->timer = delay;
        p->state = PED_IDLE;
        p->h = atan2f(tx - x, tz - z);
        p->hp = 100;
        return i;
    }
    return -1;
}

static void pax_walk_to(Ped *p, int role, float tx, float tz, float delay) {
    p->nlrole = role; p->ntx = tx; p->ntz = tz; p->timer = delay;
}

static void pax_clear(Game *g) {
    int i;
    for (i = 0; i < PAX_SLOTS; i++) if (g->ped[i].nlrole) { g->ped[i].active = 0; g->ped[i].nlrole = 0; }
}

/* lopen; geeft het aantal passagiers dat net is ingestapt (rol 2 bij de deur) */
static int pax_update(Game *g, float dt) {
    int i, boarded = 0;
    for (i = 0; i < PAX_SLOTS; i++) {
        Ped *p = &g->ped[i];
        float dx, dz, d, sp;
        if (!p->active || !p->nlrole) continue;
        if (p->timer > 0) { p->timer -= dt; p->state = PED_IDLE; p->speed = 0; continue; }
        if (p->nlrole == 1) { p->state = PED_IDLE; p->speed = 0; continue; }   /* wacht bij de halte */
        dx = p->ntx - p->x; dz = p->ntz - p->z; d = sqrtf(dx * dx + dz * dz);
        sp = p->nlrole == 2 ? 2.2f : 1.5f;   /* naar de bus/taxi: een beetje haasten */
        if (d < 0.45f || p->anim > 400.0f) {
            if (p->nlrole == 2) boarded++;
            p->active = 0; p->nlrole = 0;
            continue;
        }
        p->state = PED_WALK;
        p->speed = sp;
        p->h = approach_angle(p->h, atan2f(dx, dz), 8.0f * dt);
        p->x += dx / d * sp * dt; p->z += dz / d * sp * dt;
        p->y = world_ground_y(g->w, p->x, p->z);
        p->anim += sp * dt * 2.6f;
        if (p->nlrole == 3) { p->timer -= dt; if (p->timer < -9.0f) { p->active = 0; p->nlrole = 0; } }
    }
    return boarded;
}

static void door_pos(const Vehicle *v, float *x, float *z) {
    V3 f = fwd_of(v->h), r = right_of(v->h);
    float side = v->special == VSP_BUS ? 1.75f : 1.25f, along = v->special == VSP_BUS ? 3.0f : 0.1f;
    *x = v->x + r.x * side + f.x * along;   /* deur aan de stoepkant (rechts in de rijrichting) */
    *z = v->z + r.z * side + f.z * along;
}

/* ------------------------------------------------------------------ opzetten */

void nlj_setup(Game *g) {
    int k;
    g->job = JOB_NONE;
    g->vehTaxi = g->vehBus = g->vehPlane = -1;
    g->eu = 0;
    build_stops(g);
    if (g->firstTraffic >= 5) {
        V3 f = fwd_of(g->p.h);
        g->vehTaxi = 2; g->vehBus = 3; g->vehPlane = 4;
        for (k = 2; k <= 4; k++) {
            Vehicle *v = &g->veh[k];
            v->type = VEH_CAR; v->custom = 0; v->speed = 0; v->h = g->p.h; v->garageSlot = -1;
            v->special = k == 2 ? VSP_TAXI : (k == 3 ? VSP_BUS : VSP_PLANE);
            v->variant = k == 2 ? 2 : 1;   /* variant 2 = de gele taxi */
            v->fly = k == 4;
        }
        g->veh[2].x = g->p.x - f.x * 10.0f; g->veh[2].z = g->p.z - f.z * 10.0f;
        g->veh[3].x = g->p.x - f.x * 24.0f; g->veh[3].z = g->p.z - f.z * 24.0f;
        g->veh[2].y = world_ground_y(g->w, g->veh[2].x, g->veh[2].z);
        g->veh[3].y = world_ground_y(g->w, g->veh[3].x, g->veh[3].z);
        {
            float x, z;
            nlj_rd_to_world(g, NL_SCHIPHOL_RX, NL_SCHIPHOL_RY + 60.0, &x, &z);
            nlj_place_plane(g, x, z, 0);
        }
    }
}

void nlj_place_plane(Game *g, float x, float z, float h) {
    Vehicle *v;
    if (g->vehPlane < 0 || g->p.veh == g->vehPlane) return;
    v = &g->veh[g->vehPlane];
    v->x = x; v->z = z; v->h = h; v->y = world_ground_y(g->w, x, z);
    v->speed = 0; v->vy = 0; v->fp = v->fr = 0; v->phys = 0;
    v->active = 1;
}

void nlj_arrived(Game *g, float rx, float rz, float rh) {
    if (nlj_at_schiphol(g)) {
        V3 f = fwd_of(rh);
        nlj_place_plane(g, rx + f.x * 26.0f, rz + f.z * 26.0f, rh);
    }
}

/* ------------------------------------------------------------------ taxi */

static int pick_stop(Game *g, float x, float z, float dmin, float dmax, int avoid) {
    int t, best = -1;
    if (nS <= 0) return -1;
    for (t = 0; t < 60; t++) {
        int k = rng_int(&g->rng, nS);
        float dd = d2(S[k].x, S[k].z, x, z);
        if (k == avoid) continue;
        if (dd >= dmin * dmin && dd <= dmax * dmax) return k;
        if (best < 0 && dd > 60.0f * 60.0f) best = k;
    }
    return best;
}

static void taxi_customer(Game *g) {
    Vehicle *v = &g->veh[g->vehTaxi];
    int k = pick_stop(g, v->x, v->z, 180.0f, 1400.0f, -1);
    char b[96];
    if (k < 0) { g->job = JOB_NONE; return; }
    g->jobPaxSlot = pax_spawn(g, S[k].x + 1.0f, S[k].z + 0.5f, 1, S[k].x, S[k].z, 0);
    g->jobTX = S[k].x; g->jobTZ = S[k].z;
    snprintf(g->jobDest, sizeof(g->jobDest), "%s", S[k].name);
    g->jobPhase = 1; g->jobPhaseT = 0;
    snprintf(b, sizeof(b), "Customer waiting at %s", S[k].name);
    game_message(g, b, 3.0f);
}

static void taxi_update(Game *g, float dt) {
    Vehicle *v = &g->veh[g->vehTaxi];
    float dd = sqrtf(d2(v->x, v->z, g->jobTX, g->jobTZ));
    char b[64], b2[48];
    g->jobPhaseT += dt;
    if (g->jobPhase == 1) {
        if (dd < 11.0f && fabsf(v->speed) < 2.5f) {
            float dx, dz;
            door_pos(v, &dx, &dz);
            if (g->jobPaxSlot >= 0 && g->ped[g->jobPaxSlot].active) pax_walk_to(&g->ped[g->jobPaxSlot], 2, dx, dz, 0.2f);
            g->jobPhase = 2; g->jobPhaseT = 0;
            game_sfx(g, SFX_DOOR, v->x, v->z);
        }
        fmt_dist(b2, sizeof(b2), dd);
        snprintf(g->jobHud, sizeof(g->jobHud), "TAXI  |  Pick up at %s  |  %s", g->jobDest, b2);
    } else if (g->jobPhase == 2) {
        int still = g->jobPaxSlot >= 0 && g->ped[g->jobPaxSlot].active && g->ped[g->jobPaxSlot].nlrole == 2;
        if (fabsf(v->speed) > 4.0f && still) {   /* weggereden voordat de klant in de auto zat */
            g->ped[g->jobPaxSlot].nlrole = 1; g->ped[g->jobPaxSlot].timer = 0;
            g->jobPhase = 1;
            game_message(g, "Wait for your customer to get in!", 2.0f);
        } else if (!still || g->jobPhaseT > 7.0f) {
            float px = v->x, pz = v->z, dist;
            int k;
            if (g->jobPaxSlot >= 0) { g->ped[g->jobPaxSlot].active = 0; g->ped[g->jobPaxSlot].nlrole = 0; }
            k = pick_stop(g, px, pz, 500.0f, 3200.0f, -1);
            if (k < 0) { g->job = JOB_NONE; return; }
            g->jobTX = S[k].x; g->jobTZ = S[k].z;
            snprintf(g->jobDest, sizeof(g->jobDest), "%s", S[k].name);
            dist = sqrtf(d2(px, pz, g->jobTX, g->jobTZ));
            g->jobFare = 12.0f + dist * 0.025f;
            g->jobLimit = dist / 8.5f + 25.0f;
            g->jobT = 0;
            g->jobPhase = 3; g->jobPhaseT = 0;
            fmt_dist(b2, sizeof(b2), dist);
            snprintf(b, sizeof(b), "\"To %s, please!\" (%s)", S[k].name, b2);
            game_message(g, b, 3.5f);
        }
        snprintf(g->jobHud, sizeof(g->jobHud), "TAXI  |  Customer is getting in...");
    } else if (g->jobPhase == 3) {
        int left;
        g->jobT += dt;
        left = (int)ceilf(g->jobLimit - g->jobT);
        if (dd < 12.0f && fabsf(v->speed) < 2.5f) {
            int tip = g->jobT < g->jobLimit ? (int)(g->jobFare * 0.6f * (1.0f - g->jobT / g->jobLimit)) + 5 : 0;
            int pay = (int)g->jobFare + tip;
            float dx, dz;
            V3 r = right_of(v->h);
            door_pos(v, &dx, &dz);
            pax_spawn(g, dx, dz, 3, dx + r.x * 9.0f, dz + r.z * 9.0f, 0.3f);
            g->money += pay; g->moneyFlash = 1.2f; g->jobEarn += pay;
            g->statFares++;
            game_sfx(g, SFX_CASH, v->x, v->z);
            if (tip > 0) snprintf(b, sizeof(b), "Fare $%d + tip $%d", (int)g->jobFare, tip);
            else snprintf(b, sizeof(b), "Fare $%d (too slow for a tip)", (int)g->jobFare);
            game_message(g, b, 3.0f);
            g->jobPhase = 4; g->jobPhaseT = 0;
        }
        fmt_dist(b2, sizeof(b2), dd);
        if (left > 0) snprintf(g->jobHud, sizeof(g->jobHud), "TAXI  |  To %s  |  %s  |  tip %d:%02d", g->jobDest, b2, left / 60, left % 60);
        else snprintf(g->jobHud, sizeof(g->jobHud), "TAXI  |  To %s  |  %s", g->jobDest, b2);
    } else {
        snprintf(g->jobHud, sizeof(g->jobHud), "TAXI  |  %d fares  |  earned $%ld  |  next customer...", g->statFares, g->jobEarn);
        if (g->jobPhaseT > 3.0f) taxi_customer(g);
    }
}

/* ------------------------------------------------------------------ bus */

void nlj_bus_start(Game *g, int line) {
    const NLBusLine *L;
    if (line < 0 || line >= NL_BUS_NLINES) return;
    L = &NL_BUS_LINES[line];
    pax_clear(g);
    g->job = JOB_BUS; g->jobLine = line; g->jobStop = 0; g->jobOnboard = 0; g->jobBoardN = -1; g->jobAlightN = 0;
    g->jobPhase = 1; g->jobPhaseT = 0; g->jobEarn = 0;
    snprintf(g->banner, sizeof(g->banner), "LINE %s", L->ref);
    snprintf(g->sub, sizeof(g->sub), "%s  (%d stops)", L->route, L->n);
    g->bannerT = 4.0f; g->bannerGood = 1;
    game_sfx(g, SFX_CHECK, g->p.x, g->p.z);
}

void nlj_bus_cancel(Game *g) {
    if (g->job == JOB_BUS) { pax_clear(g); g->job = JOB_NONE; g->jobHud[0] = 0; }
}

static void stop_world(const Game *g, int line, int k, float *x, float *z) {
    const NLBusStop *s = &NL_BUS_LINES[line].stops[k];
    nlj_rd_to_world(g, s->rx, s->ry, x, z);
}

static void bus_update(Game *g, float dt, int boarded) {
    const NLBusLine *L = &NL_BUS_LINES[g->jobLine];
    Vehicle *v = &g->veh[g->vehBus];
    float sx, sz, dd;
    int last = g->jobStop == L->n - 1;
    char b[96], b2[32];
    stop_world(g, g->jobLine, g->jobStop, &sx, &sz);
    g->jobTX = sx; g->jobTZ = sz;
    dd = sqrtf(d2(v->x, v->z, sx, sz));
    g->jobPhaseT += dt;
    g->jobOnboard += boarded;
    if (g->jobPhase == 1) {
        if (g->jobBoardN < 0 && dd < 160.0f) {   /* mensen bij de halte (op het eindpunt stapt niemand meer in) */
            int n = last ? 0 : (g->jobStop == 0 ? 2 + rng_int(&g->rng, 4) : rng_int(&g->rng, 5)), i;
            if (strstr(L->stops[g->jobStop].name, "Station") || strstr(L->stops[g->jobStop].name, "Centrum")) n += 2;
            if (g->jobOnboard + n > 40) n = 40 - g->jobOnboard;
            if (n < 0) n = 0;
            for (i = 0; i < n; i++) {
                float a = i * 1.3f + rng_f(&g->rng), rr = 1.2f + 0.7f * rng_f(&g->rng);
                pax_spawn(g, sx + sinf(a) * rr, sz + cosf(a) * rr, 1, sx, sz, 0);
            }
            g->jobBoardN = n;
        }
        if (dd < 14.0f && fabsf(v->speed) < 1.3f) {   /* stoppen bij de halte: deuren open */
            int a = last ? g->jobOnboard : (g->jobOnboard > 0 ? rng_int(&g->rng, (g->jobOnboard < 5 ? g->jobOnboard : 5) + 1) : 0), i, nb = 0;
            float dx, dz;
            V3 r = right_of(v->h), f = fwd_of(v->h);
            door_pos(v, &dx, &dz);
            for (i = 0; i < a; i++)
                pax_spawn(g, dx + f.x * (i % 2 ? -4.0f : 0.0f), dz + f.z * (i % 2 ? -4.0f : 0.0f), 3,
                          dx + r.x * (7.0f + i) + f.x * (rng_f(&g->rng) * 10.0f - 5.0f), dz + r.z * (7.0f + i) + f.z * (rng_f(&g->rng) * 10.0f - 5.0f), 0.2f + i * 0.6f);
            g->jobOnboard -= a;
            for (i = 0; i < PAX_SLOTS; i++) {
                Ped *p = &g->ped[i];
                if (!p->active || p->nlrole != 1) continue;
                pax_walk_to(p, 2, dx, dz, 0.4f + a * 0.6f + nb * 0.7f);
                nb++;
            }
            g->jobAlightN = a;
            g->money += nb * 4 + 6; g->jobEarn += nb * 4 + 6; g->moneyFlash = 1.0f;
            game_sfx(g, SFX_DOOR, v->x, v->z);
            if (nb + a > 0) snprintf(b, sizeof(b), "%s: %d out, %d in", L->stops[g->jobStop].name, a, nb);
            else snprintf(b, sizeof(b), "%s: nobody waiting", L->stops[g->jobStop].name);
            game_message(g, b, 2.5f);
            g->jobPhaseT = 0;
            g->jobLimit = 2.2f + a * 0.6f + nb * 0.7f + 1.2f;   /* zo lang staan de deuren open */
            g->jobPhase = 2;
            g->statStops++;
        }
        fmt_dist(b2, sizeof(b2), dd);
        snprintf(g->jobHud, sizeof(g->jobHud), "LINE %s > %s  |  Next: %s (%s)  |  %d on board",
                 L->ref, L->stops[L->n - 1].name, L->stops[g->jobStop].name, b2, g->jobOnboard);
    } else {
        int i, waiting = 0;
        for (i = 0; i < PAX_SLOTS; i++) if (g->ped[i].active && g->ped[i].nlrole == 2) waiting++;
        if (g->jobPhaseT > g->jobLimit || (fabsf(v->speed) > 3.0f && g->jobPhaseT > 0.5f) || (waiting == 0 && g->jobPhaseT > 2.5f)) {
            if (waiting > 0) {   /* deuren dicht: wie nog liep, zit er toch in */
                for (i = 0; i < PAX_SLOTS; i++) if (g->ped[i].active && g->ped[i].nlrole == 2) { g->ped[i].active = 0; g->ped[i].nlrole = 0; }
                g->jobOnboard += waiting;
            }
            if (last) {
                int bonus = 40 + 10 * L->n;
                g->money += bonus; g->jobEarn += bonus; g->moneyFlash = 1.5f;
                snprintf(g->banner, sizeof(g->banner), "LINE %s DONE", L->ref);
                snprintf(g->sub, sizeof(g->sub), "+$%d bonus  -  earned $%ld on this ride", bonus, g->jobEarn);
                g->bannerT = 4.5f; g->bannerGood = 1;
                game_sfx(g, SFX_PASS, v->x, v->z);
                g->job = JOB_NONE; g->jobHud[0] = 0;
                g->busMenu = 1;   /* volgende lijn kiezen */
                return;
            }
            g->jobStop++; g->jobBoardN = -1; g->jobPhase = 1; g->jobPhaseT = 0;
        }
        snprintf(g->jobHud, sizeof(g->jobHud), "LINE %s  |  %s  |  doors open  |  %d on board",
                 L->ref, L->stops[g->jobStop].name, g->jobOnboard + waiting);
    }
}

/* ------------------------------------------------------------------ vlucht door Europa */

static void eu_begin(Game *g, Vehicle *v) {
    char b[96];
    g->eu = 1;
    g->euOx = v->x; g->euOz = v->z;   /* het vliegtuig staat boven Schiphol op de Europakaart */
    g->euSaveDraw = g->drawDist;
    g->euLeg = 0;
    g->jobPhase = 2;
    if (v->y < 260.0f) v->y = 260.0f;
    snprintf(g->banner, sizeof(g->banner), "EUROPE TOUR");
    snprintf(b, sizeof(b), "Fly through the golden beams: %s first", ROUTE[0].name);
    snprintf(g->sub, sizeof(g->sub), "%s", b);
    g->bannerT = 5.0f; g->bannerGood = 1;
}

static void eu_end(Game *g, Vehicle *v) {
    int bonus = 3000;
    g->eu = 0;
    g->drawDist = g->euSaveDraw > 1.0f ? g->euSaveDraw : g->drawDist;
    v->x = g->euSaveX; v->z = g->euSaveZ; v->h = g->euSaveH;
    v->y = world_ground_y(g->w, v->x, v->z) + 60.0f;   /* boven Schiphol: zelf landen */
    v->speed = 20.0f; v->vy = 0; v->fp = v->fr = 0;
    g->p.x = v->x; g->p.z = v->z; g->p.y = v->y;
    g->camYaw = v->h;
    g->money += bonus; g->jobEarn += bonus; g->moneyFlash = 1.5f;
    g->statFlights++;
    g->job = JOB_NONE; g->jobHud[0] = 0;
    snprintf(g->banner, sizeof(g->banner), "WELCOME HOME");
    snprintf(g->sub, sizeof(g->sub), "Europe tour complete!  +$%d  -  land at Schiphol (DOWN)", bonus);
    g->bannerT = 5.0f; g->bannerGood = 1;
    game_sfx(g, SFX_PASS, v->x, v->z);
}

static void flight_update(Game *g, float dt) {
    Vehicle *v = &g->veh[g->vehPlane];
    char b[96], b2[32];
    if (g->jobPhase == 1) {
        float gy = world_ground_y(g->w, v->x, v->z);
        snprintf(g->jobHud, sizeof(g->jobHud), "EUROPE TOUR  |  GAS + hold UP to take off  |  altitude %.0f / 120 m", v->y - gy);
        if (v->y - gy > 120.0f) eu_begin(g, v);
        return;
    }
    {
        float cx, cz, dd;
        g->drawDist = 3800.0f;
        city_pos(g, g->euLeg, &cx, &cz);
        g->jobTX = cx; g->jobTZ = cz;
        dd = sqrtf(d2(v->x, v->z, cx, cz));
        if (dd < EU_RING) {
            if (g->euLeg == NROUTE - 1) { eu_end(g, v); return; }
            g->money += 600; g->jobEarn += 600; g->moneyFlash = 1.2f;
            game_sfx(g, SFX_CHECK, v->x, v->z);
            g->euLeg++;
            {
                float nx, nz;
                city_pos(g, g->euLeg, &nx, &nz);
                fmt_dist(b2, sizeof(b2), sqrtf(d2(cx, cz, nx, nz)) * EU_SCALE);
                snprintf(b, sizeof(b), "%s!  +$600   Next: %s (%s)", ROUTE[g->euLeg - 1].name, ROUTE[g->euLeg].name, b2);
                game_message(g, b, 4.0f);
            }
        }
        fmt_dist(b2, sizeof(b2), dd * EU_SCALE);
        snprintf(g->jobHud, sizeof(g->jobHud), "EUROPE TOUR %d/%d  |  Next: %s  |  %s  |  %d km/h",
                 g->euLeg + 1, NROUTE, ROUTE[g->euLeg].name, b2, (int)(fabsf(v->speed) * 5.6f));
    }
}

/* ------------------------------------------------------------------ in- en uitstappen */

void nlj_enter(Game *g, int veh) {
    Vehicle *v = &g->veh[veh];
    if (v->special == VSP_TAXI) {
        if (g->job != JOB_TAXI) {
            pax_clear(g);
            g->job = JOB_TAXI; g->jobEarn = 0;
            snprintf(g->banner, sizeof(g->banner), "TAXI");
            snprintf(g->sub, sizeof(g->sub), "Pick up customers and drive them to their stop");
            g->bannerT = 3.5f; g->bannerGood = 1;
            taxi_customer(g);
        }
    } else if (v->special == VSP_BUS) {
        if (g->job != JOB_BUS) g->busMenu = 1;
    } else if (v->special == VSP_PLANE) {
        if (g->job != JOB_FLIGHT) {
            pax_clear(g);
            g->job = JOB_FLIGHT; g->jobPhase = 1; g->jobEarn = 0;
            g->euSaveX = v->x; g->euSaveZ = v->z; g->euSaveH = v->h;
            snprintf(g->banner, sizeof(g->banner), "EUROPE TOUR");
            snprintf(g->sub, sizeof(g->sub), "Take off: GAS and hold UP, climb above 120 m");
            g->bannerT = 4.5f; g->bannerGood = 1;
        }
    }
}

int nlj_can_exit(Game *g) {
    if (g->eu) { game_message(g, "You can't get out above Europe! Finish the tour.", 2.0f); return 0; }
    return 1;
}

void nlj_exit(Game *g) {
    if (g->job == JOB_TAXI) {
        if (g->statFares > 0 || g->jobEarn > 0) {
            char b[64];
            snprintf(b, sizeof(b), "Taxi shift over: earned $%ld", g->jobEarn);
            game_message(g, b, 2.5f);
        }
        pax_clear(g);
        g->job = JOB_NONE;
    } else if (g->job == JOB_BUS) {
        game_message(g, "You left the bus: line stopped", 2.0f);
        nlj_bus_cancel(g);
    } else if (g->job == JOB_FLIGHT && !g->eu) {
        g->job = JOB_NONE;
    }
    g->jobHud[0] = 0;
    g->busMenu = 0;
}

/* ------------------------------------------------------------------ elke frame */

void nlj_update(Game *g, const Input *in, float dt) {
    int boarded;
    Vehicle *v = pveh(g);
    (void)in;
    if (nS < 0) build_stops(g);
    boarded = pax_update(g, dt);
    if (g->trainCool > 0 && g->trainCool < 50.0f) g->trainCool -= dt;
    if (g->trainCool >= 50.0f && !v) {   /* na een treinreis: pas weer instappen als je even van het punt af bent */
        float bx, bz, sx, sz;
        nlj_rd_to_world(g, NL_BEVSTATION_RX, NL_BEVSTATION_RY, &bx, &bz);
        nlj_rd_to_world(g, NL_SCHIPHOL_RX, NL_SCHIPHOL_RY, &sx, &sz);
        if (d2(g->p.x, g->p.z, bx, bz) > 36.0f && d2(g->p.x, g->p.z, sx, sz) > 36.0f) g->trainCool = 0;
    }
    if (g->job == JOB_TAXI) { if (v && v->special == VSP_TAXI) taxi_update(g, dt); }
    else if (g->job == JOB_BUS) { if (v && v->special == VSP_BUS) bus_update(g, dt, boarded); }
    else if (g->job == JOB_FLIGHT) { if (v && v->special == VSP_PLANE) flight_update(g, dt); }
    else g->jobHud[0] = 0;
    /* de trein: te voet naar het blauwe punt bij Station Beverwijk of Schiphol Plaza */
    if (!v && !g->eu && g->trainCool <= 0 && !g->travelReq) {
        float bx, bz, sx, sz;
        nlj_rd_to_world(g, NL_BEVSTATION_RX, NL_BEVSTATION_RY, &bx, &bz);
        nlj_rd_to_world(g, NL_SCHIPHOL_RX, NL_SCHIPHOL_RY, &sx, &sz);
        if (d2(g->p.x, g->p.z, bx, bz) < 2.4f * 2.4f) {
            g->travelReq = 1; g->travelX = sx; g->travelZ = sz; g->travelH = g->p.h;
            game_message(g, "Train to Schiphol...", 2.5f);
        } else if (d2(g->p.x, g->p.z, sx, sz) < 2.4f * 2.4f) {
            g->travelReq = 1; g->travelX = bx; g->travelZ = bz; g->travelH = g->p.h;
            game_message(g, "Train to Beverwijk...", 2.5f);
        }
    }
}

int nlj_targets(const Game *g, V3 *out, int max) {
    if (max <= 0) return 0;
    if (g->job == JOB_TAXI && g->jobPhase != 2 && g->jobPhase != 4) { out[0] = v3(g->jobTX, 0, g->jobTZ); return 1; }
    if (g->job == JOB_BUS) { out[0] = v3(g->jobTX, 0, g->jobTZ); return 1; }
    if (g->job == JOB_FLIGHT && g->eu) { out[0] = v3(g->jobTX, 0, g->jobTZ); return 1; }
    return 0;
}

int nlj_markers(const Game *g, NLMarker *out, int max) {
    int n = 0;
    if (g->eu) {
        if (g->job == JOB_FLIGHT && n < max) {
            NLMarker *m = &out[n++];
            m->x = g->jobTX; m->z = g->jobTZ; m->r = EU_RING; m->h = 1400.0f; m->sky = 1;
            m->cr = 1.0f; m->cg = 0.8f; m->cb = 0.2f;
        }
        return n;
    }
    if ((g->job == JOB_TAXI && (g->jobPhase == 1 || g->jobPhase == 3)) || (g->job == JOB_BUS && g->jobPhase == 1)) {
        NLMarker *m = &out[n++];
        m->x = g->jobTX; m->z = g->jobTZ; m->r = g->job == JOB_BUS ? 5.0f : 4.0f; m->h = 6.0f; m->sky = 0;
        if (g->job == JOB_BUS) { m->cr = 0.2f; m->cg = 0.9f; m->cb = 1.0f; }
        else if (g->jobPhase == 1) { m->cr = 1.0f; m->cg = 0.85f; m->cb = 0.1f; }
        else { m->cr = 0.3f; m->cg = 1.0f; m->cb = 0.4f; }
    }
    if (g->p.veh < 0 && n + 2 <= max) {   /* treinpunten */
        float x, z;
        nlj_rd_to_world(g, NL_BEVSTATION_RX, NL_BEVSTATION_RY, &x, &z);
        out[n].x = x; out[n].z = z; out[n].r = 1.8f; out[n].h = 3.0f; out[n].sky = 0; out[n].cr = 0.3f; out[n].cg = 0.5f; out[n].cb = 1.0f; n++;
        nlj_rd_to_world(g, NL_SCHIPHOL_RX, NL_SCHIPHOL_RY, &x, &z);
        out[n].x = x; out[n].z = z; out[n].r = 1.8f; out[n].h = 3.0f; out[n].sky = 0; out[n].cr = 0.3f; out[n].cg = 0.5f; out[n].cb = 1.0f; n++;
    }
    return n;
}
