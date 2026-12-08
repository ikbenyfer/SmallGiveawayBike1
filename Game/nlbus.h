/* v7.4.0: echte buslijnen in Heemskerk + Beverwijk (gegenereerd door tools/build_bus_lines.py uit OpenStreetMap) */
#ifndef SGB_NLBUS_H
#define SGB_NLBUS_H

typedef struct { const char *name; double rx, ry; } NLBusStop;   /* naam van de halte, RD-coordinaten */
typedef struct { const char *ref, *route, *op; int n; const NLBusStop *stops; } NLBusLine;

extern const NLBusLine NL_BUS_LINES[];
extern const int NL_BUS_NLINES;

#endif
