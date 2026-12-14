#!/usr/bin/env python3
"""Recalcula speedup y eficiencia de todos los CSV contra una base secuencial común.

En la máquina de prueba (WSL2) el tiempo de una misma corrida secuencial varía
cerca de ±10 % según el momento (turbo, temperatura, carga del anfitrión). Cada
modo de benchmark.py mide su propia base; para que los speedups de distintos modos
sean comparables, se usan todos contra la MEDIANA de las bases de la corrida con la
misma configuración del modelo (inicial, schedule, inclusión), registradas en bases.csv.

    python scripts/base_comun.py [--bench resultados/benchmark] [--desde-log experimentos.log]

--desde-log reconstruye bases.csv a partir del registro de experimentos.sh (líneas
"p=1 h=1 S <inicial> <schedule> inc=<0|1> t=<s>"), para corridas anteriores a bases.csv.
"""
import argparse
import csv
import os
import re
import statistics

MODOS = ["hebras", "bsp", "hibrido", "ab", "desbalance"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bench", default=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                                                    "resultados", "benchmark"))
    ap.add_argument("--desde-log", default=None)
    a = ap.parse_args()
    ruta_bases = os.path.join(a.bench, "bases.csv")

    if a.desde_log:
        modo = None
        filas = []
        texto = open(a.desde_log, errors="replace").read().replace("\0", "")
        for linea in texto.splitlines():
            m = re.match(r"modo (\w+):", linea)
            if m:
                modo = m.group(1)
            m = re.match(r"\s*p=1 h=1 S (\w+) (\w+) inc=(\d)\s+t=\s*([\d.]+) s", linea)
            if m and modo:
                filas.append([modo, m.group(1), m.group(2), m.group(3), m.group(4)])
        with open(ruta_bases, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["modo", "inicial", "schedule", "inclusion", "tiempo_s"])
            w.writerows(filas)
        print(f"reconstruido {ruta_bases} con {len(filas)} bases")

    bases = {}
    with open(ruta_bases) as f:
        for b in csv.DictReader(f):
            bases.setdefault((b["inicial"], b["schedule"], b["inclusion"]), []).append(float(b["tiempo_s"]))
    t1 = {k: statistics.median(v) for k, v in bases.items()}
    for k, v in sorted(bases.items()):
        print(f"base {k}: mediana {t1[k]:.3f} s de {len(v)} ({min(v):.3f}–{max(v):.3f})")

    for modo in MODOS:
        ruta = os.path.join(a.bench, f"{modo}.csv")
        if not os.path.exists(ruta):
            continue
        with open(ruta) as f:
            filas = list(csv.DictReader(f))
        for r in filas:
            base = t1[(r["inicial"], r["schedule"], r["inclusion"])]
            if r["diseno"] == "S" and r["procesadores"] == "1" and r["hebras"] == "1":
                r["tiempo_s"] = f"{base:.6f}"
            t = float(r["tiempo_s"])
            nucleos = int(r["procesadores"]) * int(r["hebras"])
            r["speedup"] = f"{base / t:.4f}"
            r["eficiencia"] = f"{base / t / nucleos:.4f}"
        with open(ruta, "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(filas[0].keys()))
            w.writeheader()
            w.writerows(filas)
    with open(os.path.join(a.bench, "base_comun.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["inicial", "schedule", "inclusion", "mediana_s", "n", "min_s", "max_s"])
        for k, v in sorted(bases.items()):
            w.writerow([*k, f"{t1[k]:.6f}", len(v), f"{min(v):.6f}", f"{max(v):.6f}"])
    print("speedups recalculados")


if __name__ == "__main__":
    main()
