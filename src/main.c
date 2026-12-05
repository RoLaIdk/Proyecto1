#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "experiment.h"
#include "hash.h"
#include "pq.h"

static void usage(const char *prog)
{
    fprintf(stderr,
            "Uso:\n"
            "  %s experiment [carpeta_salida] [semilla]   (por defecto: results 42)\n"
            "  %s file <eventos.txt> [heap|array|list|fifo]\n"
            "Formato de eventos (una por linea, # = comentario):\n"
            "  L <id> <nivel 1-5> <hora>    llegada de un paciente\n"
            "  A <hora>                     atender al siguiente paciente\n",
            prog, prog);
}

/* Modo archivo: procesa eventos, imprime orden de atencion y espera por nivel. */
static int run_file(const char *path, const PQOps *ops)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "Error: no se puede abrir '%s'\n", path); return 1; }

    PQ *q = ops->create();
    Hash *h = hash_create(4096);
    if (!q || !h) { fprintf(stderr, "Error: sin memoria\n"); ops->destroy(q); hash_destroy(h); fclose(f); return 1; }

    Stats st = {0};
    double sum[6] = {0};
    long cnt[6] = {0}, mx[6] = {0}, last_time = 0;
    char line[256];
    int lineno = 0, errors = 0;

    printf("Orden de atencion (%s):\n  hora  id  nivel  espera\n", ops->name);
    while (fgets(line, sizeof line, f)) {
        lineno++;
        char kind;
        int id, level;
        long t;
        const char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\r' || *p == '\0') continue;

        if (sscanf(p, "L %d %d %ld", &id, &level, &t) == 3) {
            kind = 'L';
        } else if (sscanf(p, "A %ld", &t) == 1) {
            kind = 'A';
        } else {
            fprintf(stderr, "Linea %d ignorada: formato invalido\n", lineno);
            errors++;
            continue;
        }
        if (t < last_time) {
            fprintf(stderr, "Linea %d ignorada: hora menor que la del evento anterior\n", lineno);
            errors++;
            continue;
        }
        last_time = t;

        if (kind == 'L') {
            if (level < 1 || level > 5 || id < 0) {
                fprintf(stderr, "Linea %d ignorada: nivel o id invalido\n", lineno);
                errors++;
                continue;
            }
            Patient pt = {id, level, t, -1};
            int rc = hash_put(h, &pt);
            if (rc == 1) {
                fprintf(stderr, "Linea %d ignorada: id %d duplicado\n", lineno, id);
                errors++;
            } else if (rc < 0 || ops->push(q, &pt, &st) != 0) {
                fprintf(stderr, "Error: sin memoria\n");
                errors++;
                break;
            }
        } else {
            Patient out;
            if (ops->pop(q, &out, &st) != 0) {
                printf("  %4ld  (no hay pacientes en espera)\n", t);
                continue;
            }
            long w = t - out.arrival;
            printf("  %4ld  %2d  %5d  %6ld\n", t, out.id, out.level, w);
            sum[out.level] += (double)w;
            cnt[out.level]++;
            if (w > mx[out.level]) mx[out.level] = w;
        }
    }
    fclose(f);

    printf("\nEspera por nivel (promedio / maxima / atendidos):\n");
    for (int l = 1; l <= 5; l++)
        printf("  nivel %d: %8.2f / %4ld / %ld\n", l, cnt[l] ? sum[l] / (double)cnt[l] : 0.0, mx[l], cnt[l]);
    printf("Pacientes aun en espera: %zu | comparaciones: %lu\n", ops->size(q), st.cmp);

    ops->destroy(q);
    hash_destroy(h);
    return errors ? 2 : 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "experiment") == 0) {
        const char *dir = argc >= 3 ? argv[2] : "results";
        unsigned long long seed = argc >= 4 ? strtoull(argv[3], NULL, 10) : 42ULL;
        return experiment_run(dir, seed);
    }
    if (argc >= 3 && strcmp(argv[1], "file") == 0) {
        const PQOps *ops = pq_by_name(argc >= 4 ? argv[3] : "heap");
        if (!ops) { fprintf(stderr, "Estructura desconocida: %s\n", argv[3]); return 1; }
        return run_file(argv[2], ops);
    }
    usage(argv[0]);
    return 1;
}
