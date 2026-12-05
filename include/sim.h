#ifndef SIM_H
#define SIM_H
#include <stddef.h>
#include "pq.h"

typedef enum { DIST_UNIFORM, DIST_SKEWED } Dist;

typedef struct {
    char arrive;   /* 1 = llegada, 0 = atencion */
    int level;     /* nivel de la llegada */
} Event;

typedef struct {
    double time_ms;
    unsigned long cmp;
    size_t bytes;           /* estructura + tabla hash */
    long attended;
    double wavg[6];         /* espera promedio por nivel (indices 1..5) */
    long wmax[6];           /* espera maxima por nivel */
} SimResult;

const char *dist_name(Dist d);

/* Genera n eventos con semilla fija (llegada con prob. 0.55). */
Event *sim_generate(size_t n, unsigned long long seed, Dist d);

/* Procesa los eventos y luego vacia la cola. Mide solo el procesamiento. */
int sim_run(const PQOps *ops, const Event *ev, size_t n, SimResult *r);

#endif
