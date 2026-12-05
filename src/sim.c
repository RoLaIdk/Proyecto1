#include <stdlib.h>
#include <time.h>
#include "sim.h"
#include "hash.h"

static unsigned long long next_rand(unsigned long long *s)
{
    unsigned long long z = (*s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

const char *dist_name(Dist d) { return d == DIST_UNIFORM ? "uniforme" : "sesgada"; }

Event *sim_generate(size_t n, unsigned long long seed, Dist d)
{
    Event *ev = malloc(n * sizeof *ev);
    if (!ev) return NULL;
    unsigned long long st = seed;
    for (size_t i = 0; i < n; i++) {
        ev[i].arrive = (next_rand(&st) % 100) < 55;
        if (d == DIST_UNIFORM) {
            ev[i].level = (int)(next_rand(&st) % 5) + 1;
        } else {                          /* 5,10,20,30,35 % para niveles 1..5 */
            int r = (int)(next_rand(&st) % 100);
            ev[i].level = r < 5 ? 1 : r < 15 ? 2 : r < 35 ? 3 : r < 65 ? 4 : 5;
        }
    }
    return ev;
}

typedef struct {
    double sum[6];
    long cnt[6], max[6];
} Acc;

static int attend(PQ *q, const PQOps *ops, Hash *h, long tick, Stats *st, Acc *acc)
{
    Patient p;
    if (ops->pop(q, &p, st) != 0) return 0;
    Patient *rec = hash_get(h, p.id);     /* expediente por id */
    if (!rec) return -1;
    rec->attended = tick;
    long w = tick - rec->arrival;
    acc->sum[rec->level] += (double)w;
    acc->cnt[rec->level]++;
    if (w > acc->max[rec->level]) acc->max[rec->level] = w;
    return 1;
}

int sim_run(const PQOps *ops, const Event *ev, size_t n, SimResult *r)
{
    Stats st = {0};
    Acc acc = {{0}, {0}, {0}};
    PQ *q = ops->create();
    Hash *h = hash_create(n + 1);
    if (!q || !h) { ops->destroy(q); hash_destroy(h); return -1; }

    int rc = 0, next_id = 1;
    long tick = 0;
    size_t peak_bytes = 0;
    clock_t t0 = clock();
    for (size_t i = 0; i < n && rc == 0; i++, tick++) {
        if (ev[i].arrive) {
            Patient p = {next_id++, ev[i].level, tick, -1};
            if (ops->push(q, &p, &st) != 0 || hash_put(h, &p) != 0) rc = -1;
            if (ops->bytes(q) > peak_bytes) peak_bytes = ops->bytes(q);
        } else if (attend(q, ops, h, tick, &st, &acc) < 0) {
            rc = -1;
        }
    }
    while (rc == 0 && ops->size(q) > 0) {
        if (attend(q, ops, h, tick, &st, &acc) < 0) rc = -1;
        tick++;
    }
    clock_t t1 = clock();

    r->time_ms = 1000.0 * (double)(t1 - t0) / CLOCKS_PER_SEC;
    r->cmp = st.cmp;
    r->bytes = peak_bytes + hash_bytes(h);
    r->attended = 0;
    for (int l = 1; l <= 5; l++) {
        r->wavg[l] = acc.cnt[l] ? acc.sum[l] / (double)acc.cnt[l] : 0.0;
        r->wmax[l] = acc.max[l];
        r->attended += acc.cnt[l];
    }
    ops->destroy(q);
    hash_destroy(h);
    return rc;
}
