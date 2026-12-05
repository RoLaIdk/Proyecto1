#include <string.h>
#include "pq.h"

const PQOps *pq_by_name(const char *name)
{
    const PQOps *all[] = {&PQ_HEAP, &PQ_ARRAY, &PQ_LIST, &PQ_FIFO};
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++)
        if (strcmp(all[i]->name, name) == 0) return all[i];
    return NULL;
}
