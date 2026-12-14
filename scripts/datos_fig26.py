#!/usr/bin/env python3
"""Digitaliza la grilla 30x30 de la figura 26 de Liu y Estep (2025) como dato observado.

La figura (CC BY 4.0) tiene a la izquierda el mapa del relevamiento aéreo del Crown of
the Continent Ecosystem (pinos muertos en rojo) y a la derecha el recorte de 30x30 que
procesaron los autores: la imagen en escala de grises / 256, pintada con el mapa de
colores "parula" (azul = gris oscuro = rojo del mapa; verde = gris claro = fondo).

Procedimiento:
  1. Extrae la figura del PDF con pdfimages (página 23, primera imagen).
  2. Ubica el panel derecho (píxeles saturados) y promedia el color del centro de cada celda.
  3. Celdas afectadas = celdas azules. Su gris g se interpola linealmente entre el gris del
     rojo del mapa (color medio de las celdas azules) y el del fondo (verdes), proyectando el
     color de cada celda sobre el segmento azul -> verde. Densidad = 1 - g; el resto = 0.

Escribe datos/fig26_observado.csv (densidades 30x30) y datos/fig26_control.png.

    python scripts/datos_fig26.py [--pdf docs/papers/Liu_Estep_2025_RSOS.pdf]
"""
import argparse
import os
import subprocess
import tempfile

import matplotlib
matplotlib.use("Agg")
import matplotlib.image as mpimg
import matplotlib.pyplot as plt
import numpy as np

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
N = 30
PAGINA = 23


def gris(rgb):
    return 0.299 * rgb[..., 0] + 0.587 * rgb[..., 1] + 0.114 * rgb[..., 2]


def extraer(pdf):
    d = tempfile.mkdtemp()
    subprocess.run(["pdfimages", "-png", "-f", str(PAGINA), "-l", str(PAGINA), pdf, os.path.join(d, "img")],
                   check=True)
    return mpimg.imread(os.path.join(d, "img-000.png"))[:, :, :3]


def panel(a):
    """Caja del mapa de calor: columnas y filas con muchos píxeles saturados en la mitad derecha."""
    sat = (a.max(2) - a.min(2)) > 0.15
    x_ini = a.shape[1] * 3 // 5
    cols = np.where(sat[:, x_ini:].sum(0) > 600)[0] + x_ini
    filas = np.where(sat[:, x_ini:].sum(1) > 600)[0]
    return cols.min(), cols.max() + 1, filas.min(), filas.max() + 1


def celdas(a, caja):
    x0, x1, y0, y1 = caja
    cw, ch = (x1 - x0) / N, (y1 - y0) / N
    rgb = np.zeros((N, N, 3))
    for i in range(N):
        for j in range(N):
            cy, cx = int(y0 + (i + .5) * ch), int(x0 + (j + .5) * cw)
            rgb[i, j] = a[cy - 6:cy + 7, cx - 8:cx + 9].reshape(-1, 3).mean(0)
    return rgb


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pdf", default=os.path.join(RAIZ, "docs", "papers", "Liu_Estep_2025_RSOS.pdf"))
    ap.add_argument("--salida", default=os.path.join(RAIZ, "datos"))
    a = ap.parse_args()

    img = extraer(a.pdf)
    caja = panel(img)
    rgb = celdas(img, caja)
    azul = (rgb[..., 2] > rgb[..., 1] + 0.05) & (rgb[..., 2] > rgb[..., 0] + 0.2)

    # gris del rojo y del fondo, medidos en el mapa de la izquierda
    mapa = img[:, : caja[0] - 100]
    rojo = (mapa[..., 0] > 0.7) & (mapa[..., 1] < 0.35) & (mapa[..., 2] < 0.35)
    g_rojo = float(np.median(gris(mapa[rojo])))
    claro = (mapa.min(2) > 0.75) & ((mapa.max(2) - mapa.min(2)) < 0.12)
    g_fondo = float(np.median(gris(mapa[claro])))

    c_az, c_ve = rgb[azul].mean(0), rgb[~azul].mean(0)
    eje = c_ve - c_az
    t = np.clip(((rgb - c_az) @ eje) / (eje @ eje), 0, 1)
    g = g_rojo + t * (g_fondo - g_rojo)
    dens = np.where(azul, 1.0 - g, 0.0)

    os.makedirs(a.salida, exist_ok=True)
    ruta = os.path.join(a.salida, "fig26_observado.csv")
    np.savetxt(ruta, dens, delimiter=",", fmt="%.6f")

    fig, ax = plt.subplots(1, 2, figsize=(9, 4.2))
    x0, x1, y0, y1 = caja
    ax[0].imshow(img[y0:y1, x0:x1]); ax[0].set_title("figura 26 (panel derecho)"); ax[0].axis("off")
    im = ax[1].imshow(dens, cmap="Blues", vmin=0, vmax=1); ax[1].set_title("digitalizado: densidad")
    plt.colorbar(im, ax=ax[1], fraction=0.046)
    plt.savefig(os.path.join(a.salida, "fig26_control.png"), dpi=110, bbox_inches="tight")

    print(f"panel x={x0}..{x1} y={y0}..{y1}; gris rojo={g_rojo:.3f} fondo={g_fondo:.3f}")
    print(f"afectadas={int(azul.sum())} densidad media afectadas={dens[azul].mean():.3f} -> {ruta}")


if __name__ == "__main__":
    main()
