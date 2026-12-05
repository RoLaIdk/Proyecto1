#include "patient.h"

int patient_before(const Patient *a, const Patient *b, Stats *s)
{
    s->cmp++;
    if (a->level != b->level) return a->level < b->level;
    if (a->arrival != b->arrival) return a->arrival < b->arrival;
    return a->id < b->id;
}
