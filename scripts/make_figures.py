#!/usr/bin/env python3
"""Lee results/summary.csv y genera figuras (PDF/PNG) y tablas LaTeX para el articulo."""
import csv, math, os, sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

RES = sys.argv[1] if len(sys.argv) > 1 else "results"
OUT = sys.argv[2] if len(sys.argv) > 2 else "paper"
os.makedirs(OUT, exist_ok=True)

rows = list(csv.DictReader(open(os.path.join(RES, "summary.csv"))))
def get(est, dist):
    r = [x for x in rows if x["estructura"] == est and x["distribucion"] == dist]
    return sorted(r, key=lambda x: int(x["n"]))

EST = ["heap", "array", "list", "fifo"]
NAME = {"heap": "Montículo", "array": "Arreglo", "list": "Lista ordenada", "fifo": "FIFO"}
MARK = {"heap": "o", "array": "s", "list": "^", "fifo": "x"}
plt.rcParams.update({"font.size": 9})

# Fig 1: tiempo vs n (log-log) con desviacion estandar
fig, ax = plt.subplots(figsize=(4.6, 3.2))
for e in EST:
    d = get(e, "uniforme")
    n = [int(x["n"]) for x in d]
    t = [float(x["tiempo_ms_media"]) for x in d]
    s = [float(x["tiempo_ms_sd"]) for x in d]
    ax.errorbar(n, t, yerr=s, marker=MARK[e], capsize=2, label=NAME[e])
ax.set_xscale("log"); ax.set_yscale("log")
ax.set_xlabel("Número de eventos $n$"); ax.set_ylabel("Tiempo (ms)")
ax.grid(True, which="both", alpha=.3); ax.legend()
fig.tight_layout(); fig.savefig(f"{OUT}/fig_tiempo.pdf"); fig.savefig(f"{OUT}/fig_tiempo.png", dpi=200); plt.close(fig)

# Fig 2: cociente t(n)/f(n)
fig, axs = plt.subplots(1, 2, figsize=(6.6, 2.8))
for e, f, lab in [("array", lambda n: n * n, r"$t/n^2$"), ("list", lambda n: n * n, r"$t/n^2$")]:
    d = get(e, "uniforme")
    axs[0].plot([int(x["n"]) for x in d],
                [float(x["tiempo_ms_media"]) / f(int(x["n"])) * 1e6 for x in d],
                marker=MARK[e], label=NAME[e])
axs[0].set_xscale("log"); axs[0].set_xlabel("$n$"); axs[0].set_ylabel(r"$t(n)/n^2$ ($\mu$s)")
axs[0].set_title("Arreglo y lista: $O(n^2)$", fontsize=9); axs[0].grid(True, alpha=.3); axs[0].legend()
d = get("heap", "uniforme")
axs[1].plot([int(x["n"]) for x in d],
            [float(x["tiempo_ms_media"]) / (int(x["n"]) * math.log2(int(x["n"]))) * 1e6 for x in d],
            marker="o", label="Montículo")
axs[1].set_xscale("log"); axs[1].set_xlabel("$n$"); axs[1].set_ylabel(r"$t(n)/(n\log_2 n)$ ($\mu$s)")
axs[1].set_title(r"Montículo: $O(n\log n)$", fontsize=9); axs[1].grid(True, alpha=.3)
fig.tight_layout(); fig.savefig(f"{OUT}/fig_cociente.pdf"); fig.savefig(f"{OUT}/fig_cociente.png", dpi=200); plt.close(fig)

# Fig 3: espera media por nivel, montículo vs FIFO, n maximo
nmax = max(int(x["n"]) for x in rows)
h = [x for x in get("heap", "uniforme") if int(x["n"]) == nmax][0]
f = [x for x in get("fifo", "uniforme") if int(x["n"]) == nmax][0]
lv = [1, 2, 3, 4, 5]
wh = [float(h[f"wavg{l}"]) for l in lv]; wf = [float(f[f"wavg{l}"]) for l in lv]
fig, ax = plt.subplots(figsize=(4.6, 3.0))
w = 0.38
ax.bar([l - w / 2 for l in lv], wh, w, label="Montículo (prioridad)")
ax.bar([l + w / 2 for l in lv], wf, w, label="FIFO")
ax.set_yscale("log"); ax.set_xlabel("Nivel de triage (1 = más grave)")
ax.set_ylabel("Espera media (ticks)"); ax.set_xticks(lv); ax.legend(); ax.grid(True, axis="y", alpha=.3)
fig.tight_layout(); fig.savefig(f"{OUT}/fig_espera.pdf"); fig.savefig(f"{OUT}/fig_espera.png", dpi=200); plt.close(fig)

# Tablas LaTeX
with open(f"{OUT}/tabla_tiempos.tex", "w") as t:
    t.write("\\begin{tabular}{rcccc}\n\\hline\n$n$ & Montículo & Arreglo & Lista ord. & FIFO \\\\\n\\hline\n")
    for i in range(len(get("heap", "uniforme"))):
        n = get("heap", "uniforme")[i]["n"]
        cells = []
        for e in EST:
            x = get(e, "uniforme")[i]
            cells.append(f"{float(x['tiempo_ms_media']):.2f}$\\pm${float(x['tiempo_ms_sd']):.2f}")
        t.write(f"{int(n):,}".replace(",", "\\,") + " & " + " & ".join(cells) + " \\\\\n")
    t.write("\\hline\n\\end{tabular}\n")

with open(f"{OUT}/tabla_comps.tex", "w") as t:
    t.write("\\begin{tabular}{rccc}\n\\hline\n$n$ & Montículo & Arreglo & Lista ord. \\\\\n\\hline\n")
    for i in range(len(get("heap", "uniforme"))):
        n = get("heap", "uniforme")[i]["n"]
        cells = [f"{float(get(e, 'uniforme')[i]['comparaciones_media']):,.0f}".replace(",", "\\,") for e in EST[:3]]
        t.write(f"{int(n):,}".replace(",", "\\,") + " & " + " & ".join(cells) + " \\\\\n")
    t.write("\\hline\n\\end{tabular}\n")

with open(f"{OUT}/tabla_espera.tex", "w") as t:
    t.write("\\begin{tabular}{ccccc}\n\\hline\nNivel & Prom. mont. & Prom. FIFO & Máx. mont. & Máx. FIFO \\\\\n\\hline\n")
    for l in lv:
        t.write(f"{l} & {float(h[f'wavg{l}']):,.1f} & {float(f[f'wavg{l}']):,.1f} & "
                f"{float(h[f'wmax{l}']):,.0f} & {float(f[f'wmax{l}']):,.0f} \\\\\n".replace(",", "\\,"))
    t.write("\\hline\n\\end{tabular}\n")

# Datos para la discusion
print("nmax =", nmax)
for e in EST:
    d = get(e, "uniforme")
    print(e, "cmp/n^2:", [round(float(x["comparaciones_media"]) / int(x["n"]) ** 2, 4) for x in d])
    print(e, "cmp/(n log2 n):", [round(float(x["comparaciones_media"]) / (int(x["n"]) * math.log2(int(x["n"]))), 3) for x in d])
    print(e, "t/n^2 us:", [round(float(x["tiempo_ms_media"]) / int(x["n"]) ** 2 * 1e6, 4) for x in d])
    print(e, "t/(n log n) us:", [round(float(x["tiempo_ms_media"]) / (int(x["n"]) * math.log2(int(x["n"]))) * 1e6, 4) for x in d])
print("mean of level means heap :", sum(wh) / 5, " fifo:", sum(wf) / 5)
print("speedup heap vs array / list @nmax:",
      float(get("array", "uniforme")[-1]["tiempo_ms_media"]) / float(get("heap", "uniforme")[-1]["tiempo_ms_media"]),
      float(get("list", "uniforme")[-1]["tiempo_ms_media"]) / float(get("heap", "uniforme")[-1]["tiempo_ms_media"]))
