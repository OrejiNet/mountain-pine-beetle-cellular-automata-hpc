#!/usr/bin/env bash
# experimentos.sh — corre todas las mediciones del informe, en orden.
# Correr con el equipo enchufado y sin otras cargas (navegador, compilaciones...).
# Las combinaciones se arman según los núcleos físicos N de la máquina (hasta 2N hebras
# de hardware). Tiempo aproximado: 30–40 minutos en el i7-11370H (N = 4).
#
#   scripts/experimentos.sh [carpeta]      (por defecto resultados/benchmark)
#
# Cada máquina va en su propia carpeta: sus tiempos no se pueden mezclar.
set -euo pipefail
cd "$(dirname "$0")/.."
PY=${PY:-.venv/bin/python}
[ -x "$PY" ] || PY=python3
OUT=${1:-resultados/benchmark}
N=$(lscpu -p=CORE | grep -v '^#' | sort -u | wc -l)      # núcleos físicos
HW=$(nproc)                                             # hebras de hardware

# Todas las p x h (potencias de 2) que usan N/2, N y 2N hebras en total, más 4x8, que
# es la configuración mínima pedida en el curso.
CONFIGS=""
for total in $((N / 2)) "$N" "$HW"; do
    for ((p = 1; p <= total; p *= 2)); do CONFIGS+="${p}x$((total / p)),"; done
done
[[ ",$CONFIGS" == *",4x8,"* ]] || CONFIGS+="4x8,"
CONFIGS=${CONFIGS%,}
PROCS=""; for ((p = 2; p <= N; p *= 2)); do PROCS+="$p,"; done; PROCS=${PROCS%,}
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
$B --modo hebras --max "$HW"                   # 1. OpenMP 1, 2, 4... (sobre N = hyperthreading)
$B --modo bsp --max "$HW" --diseno A           # 2. BSP 1, 2, 4...
$B --modo hibrido --configs "$CONFIGS"         # 3. híbrido p x h
for p in ${PROCS//,/ }; do                     # 4. G y L
    mpirun --bind-to none --mca osc ^ucx -np "$p" ./build/medir_gl "$OUT" 2>/dev/null | tr -d '\0'
done
$B --modo ab --procs "$PROCS"                  # 5. diseño A contra B, con y sin inclusión
$B --modo desbalance --procs "$N" --max "$N"   # 6. desbalance: uniforme vs mancha; static vs dynamic
$PY scripts/base_comun.py --bench "$OUT"    # speedups contra una base común
echo "listo: $OUT"
