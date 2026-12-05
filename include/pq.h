#ifndef PQ_H
#define PQ_H
#include <stddef.h>
#include "patient.h"

/* Interfaz comun de las cuatro alternativas evaluadas. */
typedef struct PQ PQ;
typedef struct {
    const char *name;
    PQ *(*create)(void);
    int (*push)(PQ *, const Patient *, Stats *);  /* 0 ok, -1 error de memoria */
    int (*pop)(PQ *, Patient *, Stats *);         /* 0 ok, -1 estructura vacia */
    size_t (*size)(const PQ *);
    size_t (*bytes)(const PQ *);                  /* memoria estimada (nodos x sizeof) */
    void (*destroy)(PQ *);
} PQOps;

extern const PQOps PQ_HEAP;   /* monticulo binario: push/pop O(log n) */
extern const PQOps PQ_ARRAY;  /* arreglo no ordenado: push O(1), pop O(n) */
extern const PQOps PQ_LIST;   /* lista enlazada ordenada: push O(n), pop O(1) */
extern const PQOps PQ_FIFO;   /* cola circular FIFO (linea base): O(1) */

const PQOps *pq_by_name(const char *name);

/* Verifica la propiedad de monticulo (solo para pruebas). 1 = cumple. */
int heap_check(const PQ *q);

#endif
