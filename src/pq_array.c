#include <stdlib.h>
#include "pq.h"

struct PQ {
    Patient *a;
    size_t n, cap;
};

static PQ *create(void)
{
    PQ *q = calloc(1, sizeof *q);
    if (!q) return NULL;
    q->cap = 16;
    q->a = malloc(q->cap * sizeof *q->a);
    if (!q->a) { free(q); return NULL; }
    return q;
}

static int push(PQ *q, const Patient *x, Stats *s)
{
    (void)s;
    if (q->n == q->cap) {
        Patient *t = realloc(q->a, 2 * q->cap * sizeof *t);
        if (!t) return -1;
        q->a = t;
        q->cap *= 2;
    }
    q->a[q->n++] = *x;
    return 0;
}

static int pop(PQ *q, Patient *out, Stats *s)
{
    if (q->n == 0) return -1;
    size_t m = 0;
    for (size_t i = 1; i < q->n; i++)     /* busqueda lineal del minimo */
        if (patient_before(&q->a[i], &q->a[m], s)) m = i;
    *out = q->a[m];
    q->a[m] = q->a[--q->n];
    return 0;
}

static size_t size(const PQ *q) { return q->n; }
static size_t bytes(const PQ *q) { return q->cap * sizeof(Patient); }
static void destroy(PQ *q) { if (q) { free(q->a); free(q); } }

const PQOps PQ_ARRAY = {"array", create, push, pop, size, bytes, destroy};
