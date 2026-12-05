#ifndef PATIENT_H
#define PATIENT_H

/* Paciente: nivel 1 (mas grave) a 5 (menos grave). Tiempos en "ticks". */
typedef struct {
    int id;
    int level;
    long arrival;
    long attended;
} Patient;

/* Contador de operaciones (se pasa por parametro: sin variables globales). */
typedef struct {
    unsigned long cmp;
} Stats;

/* Orden de atencion: nivel, luego hora de llegada, luego id (desempate estable).
   Cuenta una comparacion en s. */
int patient_before(const Patient *a, const Patient *b, Stats *s);

#endif
