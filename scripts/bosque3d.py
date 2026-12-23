#!/usr/bin/env python3
"""
bosque3d.py — arma la página del bosque en 3D con los datos de una corrida.

    ./build/simular --filas 60 --cols 60 --anios 200 --evolucion --salida resultados/bosque3d
    python3 scripts/bosque3d.py resultados/bosque3d resultados/bosque3d/bosque-3d.html

Lee evolucion.csv, series.csv y resumen.json (los escriben simular y simular_bsp
con --evolucion) y los deja dentro de una copia de bosque3d_plantilla.html. El
resultado es un solo archivo: se abre en el navegador, sin internet ni servidor.
Más cómodo: scripts/bosque3d.sh. Sólo usa la biblioteca estándar.
"""
import argparse
import base64
import csv
import json
import math
import os
import sys
import zlib

# La densidad se guarda en un byte por celda y año: 0 (sin escarabajos) o 1..240.
# Con 240 niveles los límites de color son enteros exactos (48, 96, 144 y 180).
NIVELES = 240
LIMITES = (0.2, 0.4, 0.6, 0.75)         # las clases de src/vista.c
MAX_CELDAS = 150 * 150                  # más pinos que esto no se dibujan con fluidez


def nivel(x):
    """Densidad en (0, 1] -> 1..240, redondeada hacia arriba y sin cambiar de clase de color."""
    q = min(NIVELES, max(1, math.ceil(x * NIVELES)))
    clase = sum(x > c for c in LIMITES)
    while sum(q > round(c * NIVELES) for c in LIMITES) > clase:
        q -= 1
    while sum(q > round(c * NIVELES) for c in LIMITES) < clase:
        q += 1
    return q


def leer_corrida(carpeta):
    """Los datos que necesita la página, comprobados contra series.csv."""
    for nombre in ("evolucion.csv", "series.csv", "resumen.json"):
        if not os.path.exists(os.path.join(carpeta, nombre)):
            sys.exit(f"falta {os.path.join(carpeta, nombre)}: hay que correr el programa con --evolucion")
    with open(os.path.join(carpeta, "resumen.json"), encoding="utf-8") as f:
        r = json.load(f)
    filas, cols, anios = r["filas"], r["cols"], r["anios"]
    if filas * cols > MAX_CELDAS:
        sys.exit(f"el mapa es de {filas} x {cols}: la vista 3D admite hasta {MAX_CELDAS} celdas")
    with open(os.path.join(carpeta, "series.csv"), encoding="utf-8") as f:
        series = list(csv.DictReader(f))

    n = filas * cols
    mapas = bytearray((anios + 1) * n)
    cuenta, suma = [0] * (anios + 1), [0.0] * (anios + 1)
    otra = "evolucion.csv y series.csv no son de la misma corrida (año {})"
    with open(os.path.join(carpeta, "evolucion.csv"), encoding="utf-8") as f:
        for d in csv.DictReader(f):
            a, fila, col, x = int(d["anio"]), int(d["fila"]), int(d["col"]), float(d["densidad"])
            if a > anios or fila >= filas or col >= cols:
                sys.exit(otra.format(a))
            mapas[a * n + fila * cols + col] = nivel(x)
            cuenta[a] += 1
            suma[a] += x
    for a, s in enumerate(series):
        if cuenta[a] != int(s["infestadas"]) or abs(suma[a] - float(s["poblacion"])) > 1e-6:
            sys.exit(otra.format(a))

    return {
        "filas": filas, "cols": cols, "anios": anios,
        "procesos": r["procesadores"], "hebras": r["hebras"],
        "dinamico": r["schedule"] == "dynamic", "semilla": r["semilla"],
        "inf": cuenta, "pob": [round(x, 2) for x in suma],
        "mapas": base64.b64encode(zlib.compress(bytes(mapas), 9)).decode("ascii"),
    }


def armar(datos, plantilla):
    """La plantilla con los datos en el lugar de /*DATOS*/…/*FIN*/."""
    antes, resto = plantilla.split("/*DATOS*/", 1)
    despues = resto.split("/*FIN*/", 1)[1]
    return antes + json.dumps(datos, separators=(",", ":")) + despues


def main():
    aqui = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser(description="Página 3D con la evolución de una corrida")
    ap.add_argument("corrida", help="carpeta de --salida (con evolucion.csv)")
    ap.add_argument("pagina", help="archivo .html que se escribe")
    ap.add_argument("--plantilla", default=os.path.join(aqui, "bosque3d_plantilla.html"))
    a = ap.parse_args()
    datos = leer_corrida(a.corrida)
    with open(a.plantilla, encoding="utf-8") as f:
        html = armar(datos, f.read())
    with open(a.pagina, "w", encoding="utf-8", newline="\n") as f:
        f.write(html)
    print(f"{a.pagina}: {datos['filas']} x {datos['cols']} celdas, {datos['anios']} años, "
          f"{os.path.getsize(a.pagina) // 1024} KB")


if __name__ == "__main__":
    main()
