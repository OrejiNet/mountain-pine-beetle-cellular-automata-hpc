#!/usr/bin/env python3
"""Simulación distribuida BSP + OpenMP.

Uso previsto (si el proyecto queda en Python, con las primitivas BSP sobre mpi4py):
    mpiexec -n 4 python scripts/simular_bsp.py --rows 400 --cols 400 --steps 30
    NUMBA_NUM_THREADS=4 mpiexec -n 4 python scripts/simular_bsp.py --diseno B   # 4 procesadores x 4 hebras
"""

import argparse


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--rows", type=int, default=50)
    ap.add_argument("--cols", type=int, default=50)
    ap.add_argument("--steps", type=int, default=30)
    ap.add_argument("--seed", type=int, default=12345)
    ap.add_argument("--diseno", choices=["A", "B"], default="A",
                    help="A: halo de 1 fila, 2 superpasos/año. B: halo de 2 filas, 1 superpaso/año")
    ap.add_argument("--inicial", default="centro")
    ap.add_argument("--salida", default="resultados")
    args = ap.parse_args()

    # TODO: llamar a simular_bsp(); en el procesador 0 guardar final_bsp{p}.npy e
    #       imprimir JSON con el tiempo total y w, h y espera en bsp_sync() por procesador.
    raise NotImplementedError


if __name__ == "__main__":
    main()
