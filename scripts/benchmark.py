#!/usr/bin/env python3
"""Escalamiento fuerte: mismo problema, más hebras OpenMP o más procesadores BSP.

Uso previsto:
    python scripts/benchmark.py --modo hebras --max 8 --rows 800 --cols 800
    python scripts/benchmark.py --modo bsp    --max 8 --rows 800 --cols 800

Salida: CSV con columnas n, tiempo_s, speedup, eficiencia.
"""

import argparse


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--modo", choices=["hebras", "bsp", "hibrido"], default="hebras")
    ap.add_argument("--max", type=int, default=8)
    ap.add_argument("--rows", type=int, default=800)
    ap.add_argument("--cols", type=int, default=800)
    ap.add_argument("--steps", type=int, default=10)
    ap.add_argument("--inicial", default="uniforme")
    ap.add_argument("--salida", default="resultados/benchmark")
    args = ap.parse_args()

    # TODO: para n = 1, 2, 4, ..., max lanzar simular.py (con NUMBA_NUM_THREADS=n)
    #       o simular_bsp.py con n procesadores como subproceso, leer el tiempo y
    #       calcular speedup = T1/Tn y eficiencia = speedup/n.
    raise NotImplementedError


if __name__ == "__main__":
    main()
