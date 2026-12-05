#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "hash.h"
#include "pq.h"
#include "sim.h"

static unsigned long long rs = 12345;
static int rnd(int m)
{
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    return (int)((rs >> 33) % (unsigned)m);
}

/* Orden esperado: por (nivel, llegada, id) usando insercion simple como referencia. */
static int cmp_ref(const Patient *a, const Patient *b)
{
    if (a->level != b->level) return a->level - b->level;
    if (a->arrival != b->arrival) return a->arrival > b->arrival ? 1 : -1;
    return a->id - b->id;
}

static void test_priority(const PQOps *ops)
{
    enum { N = 500 };
    Patient ref[N];
    Stats st = {0};
    PQ *q = ops->create();
    assert(q);
    Patient dummy;
    assert(ops->pop(q, &dummy, &st) == -1);              /* cola vacia */
    for (int i = 0; i < N; i++) {
        Patient p = {i + 1, rnd(5) + 1, i / 3, -1};      /* llegadas empatadas */
        ref[i] = p;
        assert(ops->push(q, &p, &st) == 0);
        if (ops == &PQ_HEAP) assert(heap_check(q));
    }
    assert(ops->size(q) == N);
    for (int i = 1; i < N; i++) {                         /* referencia ordenada */
        Patient x = ref[i];
        int j = i - 1;
        while (j >= 0 && cmp_ref(&ref[j], &x) > 0) { ref[j + 1] = ref[j]; j--; }
        ref[j + 1] = x;
    }
    for (int i = 0; i < N; i++) {
        Patient o;
        assert(ops->pop(q, &o, &st) == 0);
        assert(o.id == ref[i].id);
        if (ops == &PQ_HEAP) assert(heap_check(q));
    }
    assert(ops->size(q) == 0);
    assert(ops->pop(q, &dummy, &st) == -1);
    ops->destroy(q);
}

static void test_fifo(void)
{
    Stats st = {0};
    PQ *q = PQ_FIFO.create();
    for (int i = 0; i < 100; i++) {
        Patient p = {i + 1, rnd(5) + 1, i, -1};
        assert(PQ_FIFO.push(q, &p, &st) == 0);
    }
    for (int i = 0; i < 100; i++) {
        Patient o;
        assert(PQ_FIFO.pop(q, &o, &st) == 0 && o.id == i + 1);
    }
    PQ_FIFO.destroy(q);
}

static void test_one_and_ties(void)
{
    Stats st = {0};
    PQ *q = PQ_HEAP.create();
    Patient a = {1, 3, 5, -1}, b = {2, 3, 5, -1}, c = {3, 3, 4, -1}, o;
    PQ_HEAP.push(q, &b, &st);
    PQ_HEAP.push(q, &a, &st);
    PQ_HEAP.push(q, &c, &st);
    PQ_HEAP.pop(q, &o, &st); assert(o.id == 3);           /* llego antes */
    PQ_HEAP.pop(q, &o, &st); assert(o.id == 1);           /* empate: menor id */
    PQ_HEAP.pop(q, &o, &st); assert(o.id == 2);
    PQ_HEAP.destroy(q);
}

static void test_hash(void)
{
    Hash *h = hash_create(8);                             /* pocas cubetas: fuerza colisiones */
    for (int i = 0; i < 1000; i++) {
        Patient p = {i, 1, 0, -1};
        assert(hash_put(h, &p) == 0);
    }
    Patient dup = {10, 2, 0, -1};
    assert(hash_put(h, &dup) == 1);
    assert(hash_count(h) == 1000);
    for (int i = 0; i < 1000; i++) assert(hash_get(h, i) && hash_get(h, i)->id == i);
    assert(hash_get(h, 5000) == NULL);
    hash_destroy(h);
}

static void test_sim(void)
{
    Event *ev = sim_generate(2000, 7, DIST_SKEWED);
    assert(ev);
    long arrivals = 0;
    for (int i = 0; i < 2000; i++) arrivals += ev[i].arrive;
    const PQOps *all[] = {&PQ_HEAP, &PQ_ARRAY, &PQ_LIST, &PQ_FIFO};
    for (int s = 0; s < 4; s++) {
        SimResult r;
        assert(sim_run(all[s], ev, 2000, &r) == 0);
        assert(r.attended == arrivals);                   /* todos son atendidos */
    }
    SimResult rh, rf;                                     /* prioridad ayuda a los graves */
    sim_run(&PQ_HEAP, ev, 2000, &rh);
    sim_run(&PQ_FIFO, ev, 2000, &rf);
    assert(rh.wavg[1] <= rf.wavg[1]);
    free(ev);
}

int main(void)
{
    test_priority(&PQ_HEAP);
    test_priority(&PQ_ARRAY);
    test_priority(&PQ_LIST);
    test_fifo();
    test_one_and_ties();
    test_hash();
    test_sim();
    printf("Todas las pruebas pasaron.\n");
    return 0;
}
