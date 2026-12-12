#!/usr/bin/env bash
# test_cli.sh — prueba de punta a punta del ejecutable simular.
set -u
BIN=${1:-./build/simular}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fallas=0
ok()    { echo "OK    cli_$1"; }
falla() { echo "FALLA cli_$1: $2"; fallas=$((fallas + 1)); }

# 1. corrida normal: tres archivos y 30 filas en final.csv
if "$BIN" --filas 30 --cols 30 --anios 5 --inicial centro --salida "$TMP/a" > "$TMP/out" 2>&1 \
   && [ -f "$TMP/a/final.csv" ] && [ -f "$TMP/a/series.csv" ] && [ -f "$TMP/a/resumen.json" ] \
   && [ "$(wc -l < "$TMP/a/final.csv")" -eq 30 ] && [ "$(wc -l < "$TMP/a/series.csv")" -eq 7 ] \
   && grep -q '^t_total=' "$TMP/out" && python3 -c "import json,sys; json.load(open(sys.argv[1]))" "$TMP/a/resumen.json"; then
    ok corrida
else
    falla corrida "$(cat "$TMP/out")"
fi

# 1b. --phi y --rho llegan a los parámetros (resumen.json)
if "$BIN" --filas 5 --cols 5 --anios 1 --phi 0.25 --rho 0.5 --salida "$TMP/f" > /dev/null 2>&1 \
   && python3 -c "import json,sys; d=json.load(open(sys.argv[1])); sys.exit(0 if (d['phi'],d['rho'])==(0.25,0.5) else 1)" "$TMP/f/resumen.json"; then
    ok phi_rho
else
    falla phi_rho "--phi/--rho no quedaron en resumen.json"
fi

# 2. CSV con dimensiones distintas -> error
printf '0,0,0,0\n0,1,0,0\n0,0,0,0\n' > "$TMP/chico.csv"
if "$BIN" --filas 30 --cols 30 --anios 1 --inicial "$TMP/chico.csv" --salida "$TMP/b" > /dev/null 2>&1; then
    falla csv_dimensiones "aceptó un CSV de 3x4 con --filas 30"
else
    ok csv_dimensiones
fi

# 3. CSV con un valor fuera de [0, 1] -> error
printf '0,0,0\n0,1.5,0\n0,0,0\n' > "$TMP/malo.csv"
if "$BIN" --filas 3 --cols 3 --anios 1 --inicial "$TMP/malo.csv" --salida "$TMP/c" > /dev/null 2>&1; then
    falla csv_rango "aceptó un valor 1.5"
else
    ok csv_rango
fi

# 4. CSV válido se carga y mantiene las dimensiones
if "$BIN" --filas 3 --cols 3 --anios 1 --inicial "$TMP/chico.csv" --salida "$TMP/d" > /dev/null 2>&1; then
    falla csv_cols "aceptó 4 columnas con --cols 3"
else
    ok csv_cols
fi
printf '0,0,0\n0,1,0\n0,0,0\n' > "$TMP/bueno.csv"
if "$BIN" --filas 3 --cols 3 --anios 2 --inicial "$TMP/bueno.csv" --salida "$TMP/e" > /dev/null 2>&1 \
   && head -2 "$TMP/e/series.csv" | tail -1 | grep -q '^0,1,1$'; then
    ok csv_valido
else
    falla csv_valido "$(head -3 "$TMP/e/series.csv" 2>&1)"
fi

# 5. opción desconocida -> error
if "$BIN" --nada 3 > /dev/null 2>&1; then falla opcion_desconocida "aceptó --nada"; else ok opcion_desconocida; fi

exit $fallas
