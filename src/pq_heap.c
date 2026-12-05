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
    if (q->n == q->cap) {
        Patient *t = realloc(q->a, 2 * q->cap * sizeof *t);
        if (!t) return -1;
        q->a = t;
        q->cap *= 2;
    }
    size_t i = q->n++;
    while (i > 0) {                       /* flotar hacia la raiz */
        size_t p = (i - 1) / 2;
        if (!patient_before(x, &q->a[p], s)) break;
        q->a[i] = q->a[p];
        i = p;
    }
    q->a[i] = *x;
    return 0;
}

static int pop(PQ *q, Patient *out, Stats *s)
{
    if (q->n == 0) return -1;
    *out = q->a[0];
    Patient last = q->a[--q->n];
    if (q->n == 0) return 0;
    size_t i = 0;
    while (2 * i + 1 < q->n) {            /* hundir */
        size_t c = 2 * i + 1;
        if (c + 1 < q->n && patient_before(&q->a[c + 1], &q->a[c], s)) c++;
        if (!patient_before(&q->a[c], &last, s)) break;
        q->a[i] = q->a[c];
        i = c;
    }
    q->a[i] = last;
    return 0;
}

static size_t size(const PQ *q) { return q->n; }
static size_t bytes(const PQ *q) { return q->cap * sizeof(Patient); }
static void destroy(PQ *q) { if (q) { free(q->a); free(q); } }

int heap_check(const PQ *q)
{
    Stats s = {0};
    for (size_t i = 1; i < q->n; i++)
        if (patient_before(&q->a[i], &q->a[(i - 1) / 2], &s)) return 0;
    return 1;
}

const PQOps PQ_HEAP = {"heap", create, push, pop, size, bytes, destroy};
