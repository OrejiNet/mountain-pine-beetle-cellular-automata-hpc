#!/usr/bin/env bash
# bosque3d.sh — la simulación en vivo en la terminal y, al terminar, la misma
# corrida como un bosque en 3D en el navegador (ver docs/vista-en-vivo.md).
#
#   scripts/bosque3d.sh [procesos] [hebras] [opciones de simular...]
#   scripts/bosque3d.sh                     # BSP: 4 procesos x 2 hebras, 200 años
#   scripts/bosque3d.sh 1 8                 # sólo OpenMP con 8 hebras
#   scripts/bosque3d.sh 4 2 --pausa-ms 1    # pasa rápido por la terminal
set -euo pipefail
cd "$(dirname "$0")/.."
P=${1:-4}; H=${2:-2}
shift $(( $# < 2 ? $# : 2 ))
SALIDA=resultados/bosque3d
PAGINA=$SALIDA/bosque-3d.html

bash scripts/vivo.sh "$P" "$H" "$@" --evolucion --salida "$SALIDA"
python3 scripts/bosque3d.py "$SALIDA" "$PAGINA"

# La página queda guardada: se puede volver a abrir sin correr de nuevo.
if command -v wslpath > /dev/null && command -v explorer.exe > /dev/null; then
    explorer.exe "$(wslpath -w "$PAGINA")" || true      # explorer.exe devuelve 1 aunque la abra
elif command -v xdg-open > /dev/null; then
    xdg-open "$PAGINA" || true
fi
