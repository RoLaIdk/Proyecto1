#include <stdlib.h>
#include "pq.h"

struct PQ {
    Patient *a;
    size_t head, n, cap;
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
    if (q->n == q->cap) {                 /* crecer y reacomodar */
        Patient *t = malloc(2 * q->cap * sizeof *t);
        if (!t) return -1;
        for (size_t i = 0; i < q->n; i++) t[i] = q->a[(q->head + i) % q->cap];
        free(q->a);
        q->a = t;
        q->head = 0;
        q->cap *= 2;
    }
    q->a[(q->head + q->n) % q->cap] = *x;
    q->n++;
    return 0;
}

static int pop(PQ *q, Patient *out, Stats *s)
{
    (void)s;
    if (q->n == 0) return -1;
    *out = q->a[q->head];
    q->head = (q->head + 1) % q->cap;
    q->n--;
    return 0;
}

static size_t size(const PQ *q) { return q->n; }
static size_t bytes(const PQ *q) { return q->cap * sizeof(Patient); }
static void destroy(PQ *q) { if (q) { free(q->a); free(q); } }

const PQOps PQ_FIFO = {"fifo", create, push, pop, size, bytes, destroy};
