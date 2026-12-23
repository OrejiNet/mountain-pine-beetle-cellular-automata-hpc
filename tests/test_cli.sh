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

# 6. calibrar: mismo CSV con 1 y con 4 hebras, encabezado y K filas
CAL=${2:-./build/calibrar}
A="--muestras 6 --replicas 2 --anios 4 --filas 12 --cols 12 --foco 6,5 --semilla 7"
if OMP_NUM_THREADS=1 "$CAL" $A --salida "$TMP/c1.csv" > /dev/null 2>&1 \
   && OMP_NUM_THREADS=4 "$CAL" $A --salida "$TMP/c4.csv" > /dev/null 2>&1 \
   && cmp -s "$TMP/c1.csv" "$TMP/c4.csv" \
   && head -1 "$TMP/c1.csv" | grep -q '^k,gamma1,phi,afectadas,densidad,complejidad$' \
   && [ "$(wc -l < "$TMP/c1.csv")" -eq 7 ] \
   && python3 -c "
import csv,sys
f=list(csv.DictReader(open(sys.argv[1])))
ok=all(0.6<=float(r['gamma1'])<=1 and 1/6<=float(r['phi'])<=5/6 and float(r['afectadas'])>0 for r in f)
sys.exit(0 if ok else 1)" "$TMP/c1.csv"; then
    ok calibrar
else
    falla calibrar "$(head -3 "$TMP/c1.csv" 2>&1)"
fi

# 7. calibrar con una salida imposible falla de inmediato (antes de simular)
inicio=$(date +%s)
if "$CAL" --muestras 100000 --replicas 50 --anios 70 --foco 15,7 --salida /no/existe/x.csv > /dev/null 2>&1; then
    falla calibrar_salida "aceptó una ruta inexistente"
elif [ $(( $(date +%s) - inicio )) -gt 2 ]; then
    falla calibrar_salida "tardó $(( $(date +%s) - inicio )) s en fallar: abre el archivo después de simular"
else
    ok calibrar_salida
fi

# 8. un entero que no cabe en int se rechaza (antes --anios 4294967297 corría 1 año)
if "$BIN" --filas 5 --cols 5 --anios 4294967297 --salida "$TMP/g" > /dev/null 2>&1; then
    falla entero_grande "aceptó --anios 4294967297"
else
    ok entero_grande
fi

# 5. opción desconocida -> error
if "$BIN" --nada 3 > /dev/null 2>&1; then falla opcion_desconocida "aceptó --nada"; else ok opcion_desconocida; fi

exit $fallas
