#!/usr/bin/env bash
# instalar_bsponmpi.sh — compila e instala BSPonMPI (W. Suijlen, 1.x) en ~/opt/bsponmpi, sin sudo.
#
# Requisitos (con sudo, una vez):  sudo apt install -y build-essential openmpi-bin libopenmpi-dev
# CMake se instala aquí en un entorno virtual de Python (.venv del repo), sin sudo.
#
# Parches respecto a las instrucciones originales, necesarios con CMake 4 y GCC 15:
#   - -DCMAKE_POLICY_VERSION_MINIMUM=3.5: su CMakeLists pide una versión mínima que CMake 4 ya no acepta.
#   - El chequeo posterior a la instalación (post-install-check) falla por el mismo motivo
#     en su proyecto de prueba; las bibliotecas y bspcc quedan instaladas igual, se ignora.
#   - BSPonMPI está escrito en C++: los programas se enlazan con mpicxx (lo hace el Makefile).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
PREFIX="${PREFIX:-$HOME/opt/bsponmpi}"
SRC="${SRC:-$HOME/src}"

command -v mpicc >/dev/null || { echo "falta OpenMPI: sudo apt install -y openmpi-bin libopenmpi-dev"; exit 1; }

if [ ! -x "$REPO/.venv/bin/cmake" ]; then
    python3 -m venv "$REPO/.venv"
    "$REPO/.venv/bin/pip" install -q cmake -r "$REPO/requirements.txt"
fi
export PATH="$REPO/.venv/bin:$PATH"

mkdir -p "$SRC"
[ -d "$SRC/bsponmpi" ] || git clone https://github.com/wijnand-suijlen/bsponmpi.git "$SRC/bsponmpi"
mkdir -p "$SRC/bsponmpi-build"
cd "$SRC/bsponmpi-build"
"$SRC/bsponmpi/configure" --prefix="$PREFIX" -DCMAKE_POLICY_VERSION_MINIMUM=3.5
make -j"$(nproc)"
make install || true          # ver nota sobre post-install-check
test -f "$PREFIX/lib/libbsponmpi.a" && test -f "$PREFIX/include/bsp.h"
echo "BSPonMPI instalado en $PREFIX. Prueba:  make hola-bsp && mpirun -np 4 ./build/hola_bsp"
