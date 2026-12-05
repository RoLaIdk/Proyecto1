#include <stdlib.h>
#include "hash.h"

typedef struct HNode {
    Patient p;
    struct HNode *next;
} HNode;

struct Hash {
    HNode **b;
    size_t nb, n;
};

static size_t slot(const Hash *h, int id)
{
    return (size_t)(((unsigned)id * 2654435761u) % (unsigned)h->nb);
}

Hash *hash_create(size_t buckets)
{
    if (buckets == 0) buckets = 1;
    Hash *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    h->b = calloc(buckets, sizeof *h->b);
    if (!h->b) { free(h); return NULL; }
    h->nb = buckets;
    return h;
}

Patient *hash_get(Hash *h, int id)
{
    for (HNode *x = h->b[slot(h, id)]; x; x = x->next)
        if (x->p.id == id) return &x->p;
    return NULL;
}

int hash_put(Hash *h, const Patient *p)
{
    if (hash_get(h, p->id)) return 1;
    HNode *x = malloc(sizeof *x);
    if (!x) return -1;
    x->p = *p;
    size_t s = slot(h, p->id);
    x->next = h->b[s];
    h->b[s] = x;
    h->n++;
    return 0;
}

size_t hash_count(const Hash *h) { return h->n; }

size_t hash_longest_chain(const Hash *h)
{
    size_t best = 0;
    for (size_t i = 0; i < h->nb; i++) {
        size_t c = 0;
        for (HNode *x = h->b[i]; x; x = x->next) c++;
        if (c > best) best = c;
    }
    return best;
}

size_t hash_bytes(const Hash *h)
{
    return h->nb * sizeof(HNode *) + h->n * sizeof(HNode);
}

void hash_destroy(Hash *h)
{
    if (!h) return;
    for (size_t i = 0; i < h->nb; i++) {
        HNode *x = h->b[i];
        while (x) { HNode *t = x->next; free(x); x = t; }
    }
    free(h->b);
    free(h);
}
