#!/usr/bin/env python3
"""Escalamiento fuerte: mismo problema, más hebras OpenMP o más procesadores BSP.

Sólo lanza los binarios de C y junta los tiempos; el modelo está en C.
Todo corre en la misma máquina: p * hebras nunca debe pasar de los núcleos físicos.

Uso previsto:
    python scripts/benchmark.py --modo hebras  --max 8 --filas 800 --cols 800
    python scripts/benchmark.py --modo bsp     --max 8 --filas 800 --cols 800 --diseno A
    python scripts/benchmark.py --modo hibrido --procesadores 4 --hebras 2

Salida: CSV con columnas modo, procesadores, hebras, tiempo_s (mediana), speedup, eficiencia.
"""

import argparse


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--modo", choices=["hebras", "bsp", "hibrido"], default="hebras")
    ap.add_argument("--max", type=int, default=8, help="máximo de hebras o procesadores")
    ap.add_argument("--procesadores", type=int, default=4, help="modo híbrido")
    ap.add_argument("--hebras", type=int, default=2, help="modo híbrido")
    ap.add_argument("--filas", type=int, default=800)
    ap.add_argument("--cols", type=int, default=800)
    ap.add_argument("--anios", type=int, default=10)
    ap.add_argument("--diseno", choices=["A", "B"], default="A")
    ap.add_argument("--inicial", default="uniforme")
    ap.add_argument("--repeticiones", type=int, default=5, help="se reporta la mediana")
    ap.add_argument("--salida", default="resultados/benchmark")
    args = ap.parse_args()

    # TODO: para n = 1, 2, 4, ..., max:
    #   - hebras:  OMP_NUM_THREADS=n ./build/simular ...
    #   - bsp:     OMP_NUM_THREADS=1 mpirun -np n ./build/simular_bsp ...
    #   - hibrido: OMP_NUM_THREADS=h mpirun -np p ./build/simular_bsp ...
    # leer el tiempo de resumen.json, repetir y quedarse con la mediana,
    # speedup = T1 / Tn, eficiencia = speedup / n; escribir el CSV.
    raise NotImplementedError


if __name__ == "__main__":
    main()
