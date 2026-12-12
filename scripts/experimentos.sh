#!/usr/bin/env bash
# experimentos.sh — corre todas las mediciones del informe, en orden.
# Correr con el equipo enchufado y sin otras cargas (navegador, compilaciones...).
# Tiempo aproximado: 30–40 minutos en el i7-11370H. Resultados en resultados/benchmark/.
set -euo pipefail
cd "$(dirname "$0")/.."
PY=${PY:-.venv/bin/python}
[ -x "$PY" ] || PY=python3
OUT=resultados/benchmark
mkdir -p "$OUT"

make -s && make -s bsp
rm -f "$OUT/bases.csv"      # las bases secuenciales de esta corrida (ver base_comun.py)

{
    date
    lscpu | grep -E "Model name|Socket|Core|Thread|MHz"
    gcc --version | head -1
    mpirun --version 2>/dev/null | head -1 || true
    uname -r
} > "$OUT/maquina.txt"

B="$PY scripts/benchmark.py --salida $OUT"
$B --modo hebras --max 8                       # 1. OpenMP 1, 2, 4 (+8 = hyperthreading)
$B --modo bsp --max 4 --diseno A               # 2. BSP 1, 2, 4
$B --modo hibrido --configs 4x1,2x2,1x4        # 3. híbrido con 4 núcleos
for p in 2 4; do                               # 4. G y L
    mpirun --bind-to none --mca osc ^ucx -np $p ./build/medir_gl "$OUT" 2>/dev/null | tr -d '\0'
done
$B --modo ab --procs 2,4                       # 5. diseño A contra B, con y sin inclusión
$B --modo desbalance --procs 4 --max 4         # 6. desbalance: uniforme vs mancha; static vs dynamic
$PY scripts/base_comun.py --bench "$OUT"    # speedups contra una base común
echo "listo: $OUT"
