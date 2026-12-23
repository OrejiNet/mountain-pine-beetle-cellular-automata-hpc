#!/usr/bin/env python3
"""Gráficos a partir de las salidas del simulador en C (CSV y JSON).

Uso:
    python scripts/graficar.py mapa       resultados/final.csv         # grilla hexagonal por densidad
    python scripts/graficar.py series     resultados/series.csv        # población e infestadas por año
    python scripts/graficar.py escala     resultados/benchmark/{hebras,bsp,hibrido}.csv
    python scripts/graficar.py ab         resultados/benchmark/ab.csv
    python scripts/graficar.py desbalance resultados/benchmark/desbalance.csv
    python scripts/graficar.py gl         resultados/benchmark/gl_p2.json resultados/benchmark/gl_p4.json

Cada tipo escribe <salida>/<tipo>.pdf (para LaTeX) y <tipo>.png (para la presentación).
Opciones: --salida carpeta (por defecto informe/figuras), --nombre para cambiar el nombre base,
--titulo, y --tema oscuro para la presentación (fondo índigo; agrega "_oscuro" al nombre).
"""

import argparse
import csv
import json
import os
import re

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib.collections import PolyCollection  # noqa: E402
from matplotlib.colors import LinearSegmentedColormap  # noqa: E402

# Paleta de referencia (validada para daltonismo en orden fijo; ver skill dataviz).
SERIE = ["#257de0", "#f47230", "#00b894", "#f2a600"]
TEXTO, TEXTO2, GRILLA = "#191919", "#666666", "#e6e6e6"
SECUENCIAL = ["#f4f4f4", "#cce3fd", "#9dc8f7", "#6aabf1", "#338ced", "#2370cd", "#1757ac", "#0e3d7e"]

# Tema oscuro (presentación): los mismos tonos escalonados para fondo oscuro.
OSCURO = {"fondo": "#221a3d", "serie": ["#338ced", "#e76624", "#00a888", "#d28e05"],
          "texto": "#f6ece6", "texto2": "#cdbcd9", "grilla": "#3a2d5c",
          "secuencial": ["#2b2150", "#0e3d7e", "#1757ac", "#2370cd", "#338ced", "#6aabf1", "#9dc8f7", "#cce3fd"]}


def aplicar_tema(oscuro):
    global SERIE, TEXTO, TEXTO2, GRILLA, SECUENCIAL
    fondo = "white"
    if oscuro:
        SERIE, TEXTO, TEXTO2, GRILLA = OSCURO["serie"], OSCURO["texto"], OSCURO["texto2"], OSCURO["grilla"]
        SECUENCIAL = OSCURO["secuencial"]
        fondo = OSCURO["fondo"]
    plt.rcParams.update({
        "font.size": 10, "axes.edgecolor": TEXTO2, "axes.labelcolor": TEXTO, "xtick.color": TEXTO2,
        "ytick.color": TEXTO2, "axes.grid": True, "grid.color": GRILLA, "grid.linewidth": 0.8,
        "axes.axisbelow": True, "axes.spines.top": False, "axes.spines.right": False, "legend.frameon": False,
        "lines.linewidth": 2, "lines.markersize": 6, "savefig.bbox": "tight", "savefig.dpi": 200,
        "figure.facecolor": fondo, "axes.facecolor": fondo, "savefig.facecolor": fondo,
        "text.color": TEXTO, "axes.titlecolor": TEXTO, "legend.labelcolor": TEXTO,
    })


def nucleos_fisicos(ruta_csv):
    """Núcleos físicos de la máquina que midió, según el maquina.txt de la misma carpeta."""
    try:
        with open(os.path.join(os.path.dirname(ruta_csv), "maquina.txt")) as f:
            return int(re.search(r"Core\(s\) per socket:\s*(\d+)", f.read()).group(1))
    except (OSError, AttributeError):
        return 4


def leer_csv(ruta):
    with open(ruta) as f:
        return list(csv.DictReader(f))


def guardar(fig, salida, nombre):
    os.makedirs(salida, exist_ok=True)
    for ext in ("pdf", "png"):
        fig.savefig(os.path.join(salida, f"{nombre}.{ext}"))
    plt.close(fig)
    print(f"escrito {salida}/{nombre}.pdf y .png")


# ------------------------------------------------------------------ mapa

def hexagonos(filas, cols):
    """Vértices de hexágonos flat-top; columnas impares bajadas media celda (como hexgrid.h)."""
    r = 1.0
    w, h = 1.5 * r, np.sqrt(3) * r
    ang = np.deg2rad(np.arange(0, 360, 60))
    base = np.stack([r * np.cos(ang), r * np.sin(ang)], axis=1)
    polys = []
    for i in range(filas):
        for j in range(cols):
            cx = j * w
            cy = -(i * h + (h / 2 if j % 2 else 0.0))      # fila 0 arriba
            polys.append(base + [cx, cy])
    return polys


def graficar_mapa(archivos, salida, nombre, titulo):
    datos = np.loadtxt(archivos[0], delimiter=",", ndmin=2)
    filas, cols = datos.shape
    cmap = LinearSegmentedColormap.from_list("densidad", SECUENCIAL)
    pc = PolyCollection(hexagonos(filas, cols), array=datos.ravel(), cmap=cmap,
                        edgecolors="face", linewidths=0.2)
    pc.set_clim(0, 1)
    lado = 5.0 if max(filas, cols) <= 80 else 6.0
    fig, ax = plt.subplots(figsize=(lado, lado * filas / cols * 1.15))
    ax.add_collection(pc)
    ax.autoscale_view()
    ax.set_aspect("equal")
    ax.axis("off")
    cb = fig.colorbar(pc, ax=ax, fraction=0.04, pad=0.02)
    cb.set_label("densidad de escarabajos π")
    cb.outline.set_visible(False)
    if titulo:
        ax.set_title(titulo, color=TEXTO)
    guardar(fig, salida, nombre)


# ---------------------------------------------------------------- series

def graficar_series(archivos, salida, nombre, titulo):
    fig, (a1, a2) = plt.subplots(1, 2, figsize=(9, 3.2))
    for k, ruta in enumerate(archivos):
        d = leer_csv(ruta)
        anio = [int(x["anio"]) for x in d]
        etiqueta = os.path.basename(os.path.dirname(os.path.abspath(ruta)))
        a1.plot(anio, [float(x["poblacion"]) for x in d], color=SERIE[k % 4], label=etiqueta)
        a2.plot(anio, [int(x["infestadas"]) for x in d], color=SERIE[k % 4], label=etiqueta)
    a1.set(xlabel="año", ylabel="población (suma de densidades)", title="Población")
    a2.set(xlabel="año", ylabel="celdas infestadas", title="Celdas infestadas")
    if len(archivos) > 1:
        a2.legend()
    if titulo:
        fig.suptitle(titulo)
    guardar(fig, salida, nombre)


# ---------------------------------------------------------------- escala

def graficar_escala(archivos, salida, nombre, titulo):
    nombres = {"hebras": "OpenMP (hebras)", "bsp": "BSP (procesos, 1 hebra)", "hibrido": "híbrido BSP × OpenMP"}
    fig, (a1, a2) = plt.subplots(1, 2, figsize=(9.5, 3.6))
    maximo = 1
    fisicos = nucleos_fisicos(archivos[0])
    # con muchas configuraciones p×h, eje x logarítmico y sólo se rotulan las que pasan de 2 hebras por núcleo
    muchas = any(len(leer_csv(ruta)) > 6 for ruta in archivos)
    for k, ruta in enumerate(archivos):
        d = leer_csv(ruta)
        modo = d[0]["modo"]
        nuc = [int(x["procesadores"]) * int(x["hebras"]) for x in d]
        sp = [float(x["speedup"]) for x in d]
        ef = [float(x["eficiencia"]) for x in d]
        maximo = max(maximo, max(nuc))
        color = SERIE[k % 4]
        estilo = dict(color=color, marker="o", label=nombres.get(modo, modo))
        if modo == "hibrido":
            # las configuraciones p×h usan los mismos núcleos: se separan un poco en x para verlas
            estilo.update(linestyle="none", marker="s")
            total = list(nuc)
            nuc = [x + (0.6 * nuc[:i].count(x) / (nuc.count(x) - 1) - 0.3 if nuc.count(x) > 1 else 0.0)
                   for i, x in enumerate(nuc)]
            if muchas:
                nuc = [t * 1.06 ** (total[:i].count(t) - (total.count(t) - 1) / 2) for i, t in enumerate(total)]
            for k, (x, y, fila) in enumerate(zip(nuc, sp, d)):
                if muchas and total[k] <= 2 * fisicos:
                    continue
                arriba = k % 2 == 1      # alterna arriba/abajo para que las etiquetas no choquen
                a1.annotate(f"{fila['procesadores']}×{fila['hebras']}", (x, y), textcoords="offset points",
                            xytext=(0, 9 if arriba else -14), ha="center", fontsize=8, color=TEXTO2)
        a1.plot(nuc, sp, **estilo)
        a2.plot(nuc, ef, **estilo)
    xs = np.arange(1, maximo + 1)
    a1.plot(xs, xs, color=TEXTO2, linestyle="--", linewidth=1, label="ideal")
    for a in (a1, a2):
        a.axvline(fisicos, color=TEXTO2, linewidth=0.8, linestyle=":")
        a.set_xlabel("núcleos usados (procesos × hebras)")
        a.set_xticks(sorted({1, 2, 4, maximo} | {2 ** k for k in range(3, 10) if 2 ** k < maximo}))
    if muchas:
        for a in (a1, a2):
            a.set_xscale("log", base=2)
            marcas = [2 ** k for k in range(10) if 2 ** k <= maximo]
            a.set_xticks(marcas, [str(m) for m in marcas])
            a.set_xlabel("hebras en total (procesos × hebras)")
        a1.set_ylim(0, 2 * fisicos)
        a1.text(fisicos * 1.05, 0.4, f"{fisicos} núcleos\nfísicos", color=TEXTO2, fontsize=8)
    else:
        a1.text(fisicos + 0.1, 0.4, f"{fisicos} núcleos\nfísicos", color=TEXTO2, fontsize=8)
    a1.set(ylabel="speedup  T₁ / Tₚ", title="Speedup")
    a2.set(ylabel="eficiencia  speedup / hebras" if muchas else "eficiencia  speedup / núcleos", title="Eficiencia", ylim=(0, 1.15))
    a1.legend(loc="upper left", fontsize=8)
    if titulo:
        fig.suptitle(titulo)
    guardar(fig, salida, nombre)


# -------------------------------------------------------------------- ab

def graficar_ab(archivos, salida, nombre, titulo):
    d = leer_csv(archivos[0])
    fig, ejes = plt.subplots(1, 2, figsize=(9, 3.4), sharey=True)
    for a, inc, sub in zip(ejes, ("1", "0"), ("con inclusión", "sin inclusión")):
        filas = [x for x in d if x["inclusion"] == inc]
        procs = sorted({int(x["procesadores"]) for x in filas})
        ancho = 0.36
        for k, dis in enumerate(("A", "B")):
            ts = [next(float(x["tiempo_s"]) for x in filas
                       if x["diseno"] == dis and int(x["procesadores"]) == p) for p in procs]
            pos = np.arange(len(procs)) + (k - 0.5) * (ancho + 0.02)
            barras = a.bar(pos, ts, ancho, color=SERIE[k], label=f"diseño {dis}")
            a.bar_label(barras, fmt="%.2f s" if len(procs) <= 2 else "%.2f", fontsize=8, color=TEXTO, padding=2)
        a.set_xticks(np.arange(len(procs)), [f"p = {p}" for p in procs])
        a.set_title(sub)
        a.grid(axis="x", visible=False)
    ejes[0].set_ylabel("tiempo total (s)")
    ejes[0].legend(loc="upper right", fontsize=8)
    if titulo:
        fig.suptitle(titulo)
    guardar(fig, salida, nombre)


# ------------------------------------------------------------ desbalance

def graficar_desbalance(archivos, salida, nombre, titulo):
    d = leer_csv(archivos[0])
    bsp = [x for x in d if x["diseno"] != "S"]
    omp = [x for x in d if x["diseno"] == "S"]
    fig, (a1, a2) = plt.subplots(1, 2, figsize=(9.5, 3.4), gridspec_kw={"width_ratios": [3, 2]})
    etiquetas = [f"{x['inicial']}\np = {x['procesadores']}" for x in bsp]
    pos = np.arange(len(bsp))
    ancho = 0.26
    series = [("w_max", "cómputo w (máx.)"), ("w_min", "cómputo w (mín.)"), ("espera_max", "espera en bsp_sync (máx.)")]
    for k, (col, lab) in enumerate(series):
        vals = [float(x[col]) for x in bsp]
        b = a1.bar(pos + (k - 1) * (ancho + 0.02), vals, ancho, color=SERIE[k], label=lab)
        a1.bar_label(b, fmt="%.2f", fontsize=7, color=TEXTO, padding=2)
    a1.set_xticks(pos, etiquetas)
    a1.set(ylabel="segundos", title="BSP: cómputo por procesador y espera")
    a1.grid(axis="x", visible=False)
    a1.legend(fontsize=8)
    ts = [float(x["tiempo_s"]) for x in omp]
    b = a2.bar(np.arange(len(omp)), ts, 0.5, color=SERIE[0])
    a2.bar_label(b, fmt="%.2f s", fontsize=8, color=TEXTO, padding=2)
    a2.set_xticks(np.arange(len(omp)), [f"schedule({x['schedule']})" for x in omp])
    h = omp[0]["hebras"] if omp else "?"
    a2.set(ylabel="tiempo total (s)", title=f"OpenMP, {h} hebras, inicial mancha")
    a2.grid(axis="x", visible=False)
    if titulo:
        fig.suptitle(titulo)
    guardar(fig, salida, nombre)


# -------------------------------------------------------------------- gl

def graficar_gl(archivos, salida, nombre, titulo):
    fig, ejes = plt.subplots(1, 2, figsize=(9.5, 3.4))
    for a, modo, sub in zip(ejes, ("put", "send"), ("bsp_put de 1 palabra (bspbench)", "bsp_send en bloques (como los halos)")):
        for k, ruta in enumerate(archivos):
            info = json.load(open(ruta))
            p = info["p"]
            d = leer_csv(os.path.join(os.path.dirname(ruta), f"gl_p{p}_{modo}.csv"))
            h = np.array([float(x["h"]) for x in d])
            t = np.array([float(x["t_s"]) for x in d]) * 1e6
            G, L = info[modo]["G_s"], info[modo]["L_s"]
            a.plot(h, t, color=SERIE[k], marker="o", markersize=4, linestyle="none", label=f"p = {p} medido")
            a.plot(h, (G * h + L) * 1e6, color=SERIE[k], linewidth=1.5,
                   label=f"p = {p}: G = {G * 1e9:.1f} ns, L = {L * 1e6:.1f} µs")
        a.set(xlabel="h (doubles enviados por procesador)", ylabel="tiempo del superpaso (µs)", title=sub)
        a.legend(fontsize=7)
    if titulo:
        fig.suptitle(titulo)
    guardar(fig, salida, nombre)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tipo", choices=["mapa", "series", "escala", "ab", "desbalance", "gl"])
    ap.add_argument("archivos", nargs="+")
    ap.add_argument("--salida", default="informe/figuras")
    ap.add_argument("--nombre", default=None)
    ap.add_argument("--titulo", default=None)
    ap.add_argument("--tema", choices=["claro", "oscuro"], default="claro")
    args = ap.parse_args()
    aplicar_tema(args.tema == "oscuro")
    nombre = args.nombre or args.tipo
    if args.tema == "oscuro":
        nombre += "_oscuro"
    f = globals()[f"graficar_{args.tipo}"]
    f(args.archivos, args.salida, nombre, args.titulo)


if __name__ == "__main__":
    main()
