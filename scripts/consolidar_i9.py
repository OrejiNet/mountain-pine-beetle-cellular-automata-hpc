#!/usr/bin/env python3
"""Junta las mediciones de resultados/benchmark_i9 en el formato que leen graficar.py y tablas_informe.py.

En el i9, OpenMP se midió en Windows (con los núcleos fijos) y BSP en WSL2, con 200 años (escalamiento)
y 50 años (diseño A contra B y desbalance). Este script no mide nada: sólo ordena esos CSV en
resultados/benchmark_i9/informe. Cada speedup es contra el secuencial de su propio sistema.

    python scripts/consolidar_i9.py
"""

import csv
import os
import shutil

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(RAIZ, "resultados", "benchmark_i9")
OUT = os.path.join(B, "informe")
CAMPOS = ["modo", "procesadores", "hebras", "diseno", "inicial", "schedule", "inclusion", "anios",
          "tiempo_s", "min_s", "max_s", "speedup", "eficiencia", "w_max", "w_min", "espera_max"]


def leer(nombre):
    with open(os.path.join(B, nombre)) as f:
        return list(csv.DictReader(f))


def escribir(nombre, filas, campos=CAMPOS):
    with open(os.path.join(OUT, nombre), "w", newline="") as f:
        w = csv.DictWriter(f, campos, restval="", extrasaction="ignore", lineterminator="\n")
        w.writeheader()
        w.writerows(filas)


def main():
    os.makedirs(OUT, exist_ok=True)
    comun = {"inicial": "uniforme", "schedule": "static", "inclusion": 1}

    escribir("hebras.csv", [dict(f, modo="hebras", procesadores=1, diseno="S", **comun)
                            for f in leer("openmp_windows_200_anios.csv")])
    wsl = leer("wsl_200_anios.csv")
    bsp = [dict(f, diseno="A", **comun) for f in wsl if f["version"] == "bsp_A"]
    escribir("bsp.csv", [dict(f, modo="bsp") for f in bsp if f["hebras"] == "1"])
    escribir("hibrido.csv", [dict(f, modo="hibrido") for f in bsp if f["hebras"] != "1"])
    sec = next(f for f in wsl if f["version"] == "secuencial")
    escribir("base_comun.csv", [dict(comun, mediana_s=sec["tiempo_s"], n=3, min_s=sec["min_s"], max_s=sec["max_s"])],
             ["inicial", "schedule", "inclusion", "mediana_s", "n", "min_s", "max_s"])

    escribir("ab.csv", [f for f in leer("ab_50_anios.csv") if f["diseno"] != "S"])
    escribir("desbalance.csv",
             [f for f in leer("desbalance_bsp.csv") if f["anios"] == "50" and f["procesadores"] == "16"]
             + [dict(f, modo="desbalance", procesadores=1, diseno="S", inicial="mancha", inclusion=1)
                for f in leer("desbalance_hebras_windows.csv") if f["anios"] == "50"])

    shutil.copy(os.path.join(B, "calibracion_windows.csv"), os.path.join(OUT, "escalamiento.csv"))
    shutil.copy(os.path.join(B, "calibracion_principal.log"), os.path.join(OUT, "simulaciones.log"))
    for p in (2, 4, 8, 16):
        for fin in (".json", "_put.csv", "_send.csv"):
            shutil.copy(os.path.join(B, f"gl_p{p}{fin}"), OUT)
    shutil.copy(os.path.join(B, "maquina.txt"), OUT)
    print(f"escrito {OUT}")


if __name__ == "__main__":
    main()
