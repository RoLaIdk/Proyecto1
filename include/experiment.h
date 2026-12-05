#ifndef EXPERIMENT_H
#define EXPERIMENT_H
/* Corre todo el diseno experimental y escribe results/raw.csv y results/summary.csv. */
int experiment_run(const char *outdir, unsigned long long base_seed);
#endif
