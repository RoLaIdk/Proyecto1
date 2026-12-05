#include <stdlib.h>
#include "pq.h"

typedef struct Node {
    Patient p;
    struct Node *next;
} Node;

struct PQ {
    Node *head;
    size_t n, peak;
};

static PQ *create(void) { return calloc(1, sizeof(PQ)); }

static int push(PQ *q, const Patient *x, Stats *s)
{
    Node *nd = malloc(sizeof *nd);
    if (!nd) return -1;
    nd->p = *x;
    Node **pp = &q->head;                 /* insercion ordenada */
    while (*pp && !patient_before(x, &(*pp)->p, s)) pp = &(*pp)->next;
    nd->next = *pp;
    *pp = nd;
    if (++q->n > q->peak) q->peak = q->n;
    return 0;
}

static int pop(PQ *q, Patient *out, Stats *s)
{
    (void)s;
    if (!q->head) return -1;
    Node *nd = q->head;
    *out = nd->p;
    q->head = nd->next;
    free(nd);
    q->n--;
    return 0;
}

static size_t size(const PQ *q) { return q->n; }
static size_t bytes(const PQ *q) { return q->peak * sizeof(Node); }

static void destroy(PQ *q)
{
    if (!q) return;
    while (q->head) { Node *t = q->head; q->head = t->next; free(t); }
    free(q);
}

const PQOps PQ_LIST = {"list", create, push, pop, size, bytes, destroy};
