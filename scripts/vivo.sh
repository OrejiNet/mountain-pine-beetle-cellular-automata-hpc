#!/usr/bin/env bash
# vivo.sh — simulación en vivo en la terminal (ver docs/vista-en-vivo.md).
#
#   scripts/vivo.sh [procesos] [hebras] [opciones de simular...]
#   scripts/vivo.sh                 # BSP: 4 procesos x 2 hebras, 200 años
#   scripts/vivo.sh 1 8             # sólo OpenMP con 8 hebras
#   scripts/vivo.sh 4 2 --pausa-ms 50
set -euo pipefail
cd "$(dirname "$0")/.."
P=${1:-4}; H=${2:-2}
shift $(( $# < 2 ? $# : 2 ))

# Bajo mpirun el programa no ve el tamaño de la terminal: se lo pasamos.
read -r LINES COLUMNS < <(stty size 2>/dev/null || echo 50 120)
export LINES COLUMNS OMP_NUM_THREADS="$H"
trap 'printf "\033[0m\033[?25h\033[?7h"' EXIT      # devuelve el cursor aunque se corte con Ctrl+C

OPC=(--filas 60 --cols 60 --anios 200 --inicial centro --vivo emoji --salida /tmp/vivo "$@")
if [ "$P" -eq 1 ]; then
    ./build/simular "${OPC[@]}"
else
    mpirun --bind-to none --oversubscribe --mca osc '^ucx' -x OMP_NUM_THREADS -x LINES -x COLUMNS \
        -np "$P" ./build/simular_bsp "${OPC[@]}"
fi
