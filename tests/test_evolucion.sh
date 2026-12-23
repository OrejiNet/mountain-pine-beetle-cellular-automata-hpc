#!/usr/bin/env bash
# test_evolucion.sh — simular_bsp --evolucion escribe los mismos mapas que simular.
#   MPIRUN="mpirun --bind-to none" tests/test_evolucion.sh [carpeta de los ejecutables]
set -u
B=${1:-./build}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
O="--filas 31 --cols 26 --anios 15 --inicial centro --evolucion"
fallas=0
OMP_NUM_THREADS=1 "$B/simular" $O --salida "$TMP/s" > /dev/null || exit 1
for d in A B; do
    if OMP_NUM_THREADS=2 ${MPIRUN:-mpirun --bind-to none} -x OMP_NUM_THREADS -np 3 "$B/simular_bsp" $O --diseno $d --salida "$TMP/$d" > /dev/null \
       && [ "$(wc -l < "$TMP/s/evolucion.csv")" -gt 16 ] \
       && cmp "$TMP/s/evolucion.csv" "$TMP/$d/evolucion.csv" && cmp "$TMP/s/final.csv" "$TMP/$d/final.csv"; then
        echo "OK    evolucion_bsp_$d"
    else
        echo "FALLA evolucion_bsp_$d"; fallas=$((fallas + 1))
    fi
done
exit $fallas
