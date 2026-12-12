#!/usr/bin/env bash
# calibracion.sh — todos los resultados de la calibración (sección "Calibración con datos reales").
# Correr sin otra carga en la máquina (~45 min con 4 núcleos).
#   1. datos observados desde la figura 26 del paper
#   2. pilotos 1000 x 10 con T = 50, 60, 70, 80 años -> elección de T y tabla de sensibilidad
#   3. corrida principal 1000 x 50 con T = 70 -> posterior y figura
#   4. escalamiento de calibrar (100 x 10, T = 70) con 1, 2, 4 y 8 hebras
#   5. techo del hardware: 4 procesos independientes de 1 hebra vs 1 solo
set -euo pipefail
cd "$(dirname "$0")/.."
PY=${PY:-.venv/bin/python}
OUT=resultados/calibracion
FOCO=15,7            # centroide del patrón observado (scripts/datos_fig26.py)
SEM=20261212
LUGARES="{2,3},{4,5},{6,7},{0,1}"
mkdir -p "$OUT"
make -s build/calibrar

$PY scripts/datos_fig26.py

for T in 50 60 70 80; do
    OMP_NUM_THREADS=4 OMP_PLACES="$LUGARES" OMP_PROC_BIND=close \
        ./build/calibrar --muestras 1000 --replicas 10 --anios $T --foco $FOCO --semilla 1 \
        --salida "$OUT/piloto_T$T.csv"
done
$PY scripts/calibracion.py --sensibilidad 50 60 70 80

OMP_NUM_THREADS=4 OMP_PLACES="$LUGARES" OMP_PROC_BIND=close \
    ./build/calibrar --muestras 1000 --replicas 50 --anios 70 --foco $FOCO --semilla $SEM \
    --salida "$OUT/simulaciones.csv" | tee "$OUT/simulaciones.log"
$PY scripts/calibracion.py

echo "hebras,tiempo_s" > "$OUT/escalamiento.csv"
for h in 1 2 4 8; do
    L="$LUGARES"; [ $h = 8 ] && L=threads
    t=$(OMP_NUM_THREADS=$h OMP_PLACES="$L" OMP_PROC_BIND=close ./build/calibrar --muestras 100 --replicas 10 \
        --anios 70 --foco $FOCO --semilla 1 --salida /dev/null | sed -E 's/t_total=([0-9.]+).*/\1/')
    echo "$h,$t" >> "$OUT/escalamiento.csv"
done

uno() { OMP_NUM_THREADS=1 taskset -c "$1" ./build/calibrar --muestras 25 --replicas 10 --anios 70 --foco $FOCO \
        --semilla 1 --salida /dev/null | sed -E 's/t_total=([0-9.]+).*/\1/'; }
solo=$(uno 2)
TMPD=$(mktemp -d)
for c in 0 2 4 6; do uno $c > "$TMPD/$c" & done; wait
max=$(sort -g "$TMPD"/* | tail -1); rm -rf "$TMPD"
printf 'prueba,tiempo_s\n1 proceso solo (25 muestras x 10 replicas),%s\n4 procesos simultaneos (cada uno 25 x 10; maximo),%s\n' \
    "$solo" "$max" > "$OUT/techo_hardware.csv"

$PY scripts/tablas_informe.py
echo "listo: $OUT"
