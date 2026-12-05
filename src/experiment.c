#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "experiment.h"
#include "sim.h"

#define NSIZES 5
#define NREPS 5
#define NSTRUCT 4

static const size_t SIZES[NSIZES] = {1000, 3000, 10000, 30000, 100000};

static void mean_std(const double *x, int n, double *m, double *sd)
{
    double s = 0, v = 0;
    for (int i = 0; i < n; i++) s += x[i];
    *m = s / n;
    for (int i = 0; i < n; i++) v += (x[i] - *m) * (x[i] - *m);
    *sd = n > 1 ? sqrt(v / (n - 1)) : 0.0;
}

static FILE *open_out(const char *dir, const char *name)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "w");
    if (!f) fprintf(stderr, "No se pudo crear %s (existe la carpeta?)\n", path);
    return f;
}

int experiment_run(const char *outdir, unsigned long long base_seed)
{
    const PQOps *ops[NSTRUCT] = {&PQ_HEAP, &PQ_ARRAY, &PQ_LIST, &PQ_FIFO};
    const Dist dists[2] = {DIST_UNIFORM, DIST_SKEWED};
    FILE *raw = open_out(outdir, "raw.csv");
    FILE *sum = open_out(outdir, "summary.csv");
    if (!raw || !sum) { if (raw) fclose(raw); if (sum) fclose(sum); return 1; }

    fprintf(raw, "estructura,distribucion,n,rep,tiempo_ms,comparaciones,bytes,atendidos,"
                 "wavg1,wavg2,wavg3,wavg4,wavg5,wmax1,wmax2,wmax3,wmax4,wmax5\n");
    fprintf(sum, "estructura,distribucion,n,tiempo_ms_media,tiempo_ms_sd,comparaciones_media,"
                 "bytes,wavg1,wavg2,wavg3,wavg4,wavg5,wmax1,wmax2,wmax3,wmax4,wmax5\n");

    for (int d = 0; d < 2; d++) {
        for (int si = 0; si < NSIZES; si++) {
            size_t n = SIZES[si];
            /* Para n pequenos se repite la corrida interna y se promedia (clock() es grueso). */
            int inner = (int)(200000 / n);
            if (inner < 1) inner = 1;
            SimResult res[NSTRUCT][NREPS];
            for (int rep = 0; rep < NREPS; rep++) {
                unsigned long long seed = base_seed * 1000003ULL + (unsigned long long)n * 31ULL
                                          + (unsigned long long)rep;
                Event *ev = sim_generate(n, seed, dists[d]);
                if (!ev) { fprintf(stderr, "Sin memoria\n"); fclose(raw); fclose(sum); return 1; }
                for (int s = 0; s < NSTRUCT; s++) {
                    double tsum = 0;
                    SimResult r;
                    for (int k = 0; k < inner; k++) {
                        if (sim_run(ops[s], ev, n, &r) != 0) {
                            fprintf(stderr, "Error en la simulacion\n");
                            free(ev); fclose(raw); fclose(sum);
                            return 1;
                        }
                        tsum += r.time_ms;
                    }
                    r.time_ms = tsum / inner;
                    res[s][rep] = r;
                    fprintf(raw, "%s,%s,%zu,%d,%.4f,%lu,%zu,%ld", ops[s]->name, dist_name(dists[d]),
                            n, rep, r.time_ms, r.cmp, r.bytes, r.attended);
                    for (int l = 1; l <= 5; l++) fprintf(raw, ",%.2f", r.wavg[l]);
                    for (int l = 1; l <= 5; l++) fprintf(raw, ",%ld", r.wmax[l]);
                    fprintf(raw, "\n");
                }
                free(ev);
            }
            for (int s = 0; s < NSTRUCT; s++) {
                double t[NREPS], c[NREPS], tm, tsd, cm, csd;
                for (int rep = 0; rep < NREPS; rep++) {
                    t[rep] = res[s][rep].time_ms;
                    c[rep] = (double)res[s][rep].cmp;
                }
                mean_std(t, NREPS, &tm, &tsd);
                mean_std(c, NREPS, &cm, &csd);
                fprintf(sum, "%s,%s,%zu,%.4f,%.4f,%.1f,%zu", ops[s]->name, dist_name(dists[d]), n,
                        tm, tsd, cm, res[s][0].bytes);
                for (int l = 1; l <= 5; l++) {
                    double w[NREPS], wm, wsd;
                    for (int rep = 0; rep < NREPS; rep++) w[rep] = res[s][rep].wavg[l];
                    mean_std(w, NREPS, &wm, &wsd);
                    fprintf(sum, ",%.2f", wm);
                }
                for (int l = 1; l <= 5; l++) {
                    double w[NREPS], wm, wsd;
                    for (int rep = 0; rep < NREPS; rep++) w[rep] = (double)res[s][rep].wmax[l];
                    mean_std(w, NREPS, &wm, &wsd);
                    fprintf(sum, ",%.1f", wm);
                }
                fprintf(sum, "\n");
            }
            fprintf(stderr, "  [%s] n=%zu listo\n", dist_name(dists[d]), n);
        }
    }
    fclose(raw);
    fclose(sum);
    fprintf(stderr, "Resultados en %s/raw.csv y %s/summary.csv\n", outdir, outdir);
    return 0;
}
