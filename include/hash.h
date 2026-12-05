#ifndef HASH_H
#define HASH_H
#include <stddef.h>
#include "patient.h"

/* Tabla hash id -> paciente, con encadenamiento. Esperado O(1) por operacion. */
typedef struct Hash Hash;

Hash *hash_create(size_t buckets);
int hash_put(Hash *h, const Patient *p);   /* 0 ok, 1 id duplicado, -1 sin memoria */
Patient *hash_get(Hash *h, int id);        /* NULL si no existe */
size_t hash_count(const Hash *h);
size_t hash_longest_chain(const Hash *h);
size_t hash_bytes(const Hash *h);
void hash_destroy(Hash *h);

#endif
