#!/usr/bin/env python3
"""Gráficos a partir de las salidas del simulador en C (CSV y JSON).

Uso previsto:
    python scripts/graficar.py mapa    resultados/final.csv       # grilla hexagonal coloreada por densidad
    python scripts/graficar.py series  resultados/series.csv      # población y celdas infestadas por año
    python scripts/graficar.py escala  resultados/benchmark/*.csv # speedup y eficiencia
"""

import argparse


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tipo", choices=["mapa", "series", "escala"])
    ap.add_argument("archivos", nargs="+")
    ap.add_argument("--salida", default="resultados/figuras")
    args = ap.parse_args()

    # TODO: leer los CSV (numpy o csv) y graficar con matplotlib.
    #   mapa:   hexágonos "flat-top", columnas impares desplazadas media celda hacia abajo
    #   series: dos ejes, población y celdas infestadas
    #   escala: speedup (con la recta ideal) y eficiencia, contra núcleos
    raise NotImplementedError


if __name__ == "__main__":
    main()
