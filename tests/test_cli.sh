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

# 9. --evolucion guarda el mapa de cada año (el último es final.csv y las cuentas son las de
#    series.csv), no cambia el resultado, y sin la opción no se escribe
O="--filas 20 --cols 17 --anios 12 --inicial centro"
if "$BIN" $O --evolucion --salida "$TMP/ev" > /dev/null 2>&1 \
   && "$BIN" $O --salida "$TMP/ev0" > /dev/null 2>&1 \
   && cmp -s "$TMP/ev/final.csv" "$TMP/ev0/final.csv" && cmp -s "$TMP/ev/series.csv" "$TMP/ev0/series.csv" \
   && [ ! -e "$TMP/ev0/evolucion.csv" ] && python3 -c "
import csv,sys
d=sys.argv[1]
mapa=[[[0.0]*17 for _ in range(20)] for _ in range(13)]
for r in csv.DictReader(open(d+'/evolucion.csv')): mapa[int(r['anio'])][int(r['fila'])][int(r['col'])]=float(r['densidad'])
fin=[[float(x) for x in l.split(',')] for l in open(d+'/final.csv')]
ok=mapa[12]==fin
for r in csv.DictReader(open(d+'/series.csv')):
    m=mapa[int(r['anio'])]
    pob=0.0
    for f in m:                  # misma suma que el programa: por fila y luego en orden de filas
        s=0.0
        for x in f: s+=x
        pob+=s
    ok=ok and pob==float(r['poblacion']) and sum(x>0 for f in m for x in f)==int(r['infestadas'])
sys.exit(0 if ok else 1)" "$TMP/ev"; then
    ok evolucion
else
    falla evolucion "$(head -3 "$TMP/ev/evolucion.csv" 2>&1)"
fi

# 10. la página 3D lleva los mapas de evolucion.csv (las mismas celdas, cada densidad a menos de
#     1/240 y en su clase de color) y no se arma con una corrida sin --evolucion ni con otra corrida
B3D="$(dirname "$0")/../scripts/bosque3d.py"
mkdir "$TMP/mezcla" && cp "$TMP/ev/evolucion.csv" "$TMP/mezcla/" && cp "$TMP/e/series.csv" "$TMP/e/resumen.json" "$TMP/mezcla/"
if python3 "$B3D" "$TMP/ev" "$TMP/ev/bosque.html" > /dev/null \
   && ! python3 "$B3D" "$TMP/ev0" "$TMP/no.html" > /dev/null 2>&1 \
   && ! python3 "$B3D" "$TMP/mezcla" "$TMP/no.html" > /dev/null 2>&1 && [ ! -e "$TMP/no.html" ] \
   && python3 -c "
import base64,csv,json,sys,zlib
d=sys.argv[1]
D=json.loads(open(d+'/bosque.html',encoding='utf-8').read().split('const D = ',1)[1].split(';\n',1)[0])
m=zlib.decompress(base64.b64decode(D['mapas']))
real=[0.0]*(13*20*17)
for r in csv.DictReader(open(d+'/evolucion.csv')): real[(int(r['anio'])*20+int(r['fila']))*17+int(r['col'])]=float(r['densidad'])
clase=lambda x: sum(x>c for c in (0,.2,.4,.6,.75))
nivel=lambda q: sum(q>c for c in (0,48,96,144,180))
ok=(D['filas'],D['cols'],D['anios'],D['procesos'])==(20,17,12,1) and len(m)==len(real)
ok=ok and all(clase(x)==nivel(q) and abs(x-q/240)<1/240 for x,q in zip(real,m))
sys.exit(0 if ok else 1)" "$TMP/ev"; then
    ok bosque3d
else
    falla bosque3d "la página no lleva los datos de evolucion.csv"
fi

# 5. opción desconocida -> error
if "$BIN" --nada 3 > /dev/null 2>&1; then falla opcion_desconocida "aceptó --nada"; else ok opcion_desconocida; fi

exit $fallas
