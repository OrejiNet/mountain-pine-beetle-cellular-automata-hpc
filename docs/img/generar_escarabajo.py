#!/usr/bin/env python3
"""Ilustración lofi del escarabajo del pino (Dendroctonus ponderosae) -> docs/img/escarabajo.png

Vista dorsal sobre corteza de pino, al atardecer, dentro de un círculo con
fondo transparente (para usarla como insignia en la presentación o el README).

    python docs/img/generar_escarabajo.py
"""

import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

TAM = 640                 # tamaño final (px)
S = 3                     # supermuestreo
W = TAM * S
AQUI = os.path.dirname(os.path.abspath(__file__))
rng = np.random.default_rng(7)


def hexrgb(c):
    c = c.lstrip("#")
    return tuple(int(c[i:i + 2], 16) for i in (0, 2, 4))


def degradado_vertical(paradas, w, h):
    y = np.linspace(0, 1, h)[:, None]
    img = np.zeros((h, w, 3))
    for k in range(3):
        img[:, :, k] = np.interp(y, [p for p, _ in paradas], [hexrgb(c)[k] for _, c in paradas])
    return Image.fromarray(img.astype(np.uint8)).convert("RGBA")


def relleno_con_luz(mascara, oscuro, claro, luz=(-0.6, -0.8)):
    """Rellena una máscara con un degradado lineal en la dirección de la luz."""
    yy, xx = np.mgrid[0:W, 0:W].astype(np.float32) / W
    t = (xx - 0.5) * -luz[0] + (yy - 0.5) * -luz[1]
    t = (t - t.min()) / (t.max() - t.min())
    a, b = np.array(hexrgb(oscuro)), np.array(hexrgb(claro))
    col = (a[None, None, :] * (1 - t[..., None]) + b[None, None, :] * t[..., None]).astype(np.uint8)
    capa = Image.fromarray(col).convert("RGBA")
    capa.putalpha(mascara)
    return capa


def mascara(dibujar):
    m = Image.new("L", (W, W), 0)
    dibujar(ImageDraw.Draw(m))
    return m


def main():
    c = W / 2
    u = W / 100.0          # unidad: el dibujo vive en 100 x 100

    # --- Fondo: cielo de atardecer + sol ------------------------------------------
    img = degradado_vertical([(0, "#2a1a52"), (0.45, "#7a3f86"), (0.75, "#e0787f"), (1, "#ffbf8a")], W, W)
    d = ImageDraw.Draw(img)
    for _ in range(90):                                     # estrellas
        x, y = rng.uniform(0, W), rng.uniform(0, W * 0.4)
        r = rng.choice([1.0, 1.5, 2.2]) * S
        d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 238, 225, int(rng.uniform(80, 200))))
    brillo = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ImageDraw.Draw(brillo).ellipse([70 * u - 26 * u, 30 * u - 26 * u, 70 * u + 26 * u, 30 * u + 26 * u],
                                   fill=(255, 190, 140, 110))
    img = Image.alpha_composite(img, brillo.filter(ImageFilter.GaussianBlur(9 * u)))
    ImageDraw.Draw(img).ellipse([70 * u - 13 * u, 30 * u - 13 * u, 70 * u + 13 * u, 30 * u + 13 * u],
                                fill=(255, 222, 165, 255))

    # --- Corteza de pino (placas) en diagonal -----------------------------------------
    corteza = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    dc = ImageDraw.Draw(corteza)
    dc.polygon([(0, 46 * u), (W, 30 * u), (W, W), (0, W)], fill=hexrgb("#4a2633") + (255,))
    y0 = 38 * u
    while y0 < W:
        alto_fila = rng.uniform(3.6, 6.5) * u
        x = -rng.uniform(2, 12) * u
        while x < W + 10 * u:
            ancho = rng.uniform(6, 20) * u
            alto = alto_fila * rng.uniform(0.75, 1.0)
            inclinacion = -0.16 * x
            tono = rng.choice(["#6b3440", "#7d3f45", "#8a4a4a", "#5c2c3a", "#9a5550"])
            j = lambda: rng.uniform(-0.9, 0.9) * u
            pts = [(x + j(), y0 + inclinacion + j()), (x + ancho + j(), y0 + inclinacion - 0.16 * ancho + j()),
                   (x + ancho - 1.5 * u + j(), y0 + alto + inclinacion - 0.16 * ancho + j()), (x + 1.5 * u + j(), y0 + alto + inclinacion + j())]
            dc.polygon(pts, fill=hexrgb(tono) + (255,))
            dc.line(pts[:2], fill=(255, 190, 160, 70), width=max(1, int(0.35 * u)))   # borde con luz
            x += ancho + rng.uniform(0.6, 1.6) * u
        y0 += alto_fila + rng.uniform(0.5, 1.2) * u
    mascara_corteza = Image.new("L", (W, W), 0)
    ImageDraw.Draw(mascara_corteza).polygon([(0, 46 * u), (W, 30 * u), (W, W), (0, W)], fill=255)
    corteza.putalpha(Image.composite(corteza.getchannel("A"), Image.new("L", (W, W), 0), mascara_corteza))
    img = Image.alpha_composite(img, corteza)
    # agujas de pino caídas (rojizas: pinos ya muertos)
    da = ImageDraw.Draw(img)
    for _ in range(26):
        x, y = rng.uniform(5, 95) * u, rng.uniform(55, 96) * u
        ang = rng.uniform(0, math.pi)
        L = rng.uniform(5, 9) * u
        col = hexrgb(rng.choice(["#c4573f", "#d9744a", "#a8433a"])) + (230,)
        for s in (-1, 1):
            a2 = ang + s * 0.18
            da.line([(x, y), (x + L * math.cos(a2), y + L * math.sin(a2))], fill=col, width=max(1, int(0.55 * u)))

    # --- Escarabajo (vista dorsal), centrado y un poco girado -------------------------
    bicho = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    db = ImageDraw.Draw(bicho)
    cx, cy = c, 56 * u
    patas_col = hexrgb("#24130f") + (255,)
    grosor = int(2.3 * u)

    def P(x, y):                       # coordenadas del bicho en unidades -> píxeles
        return (cx + x * u, cy + y * u)

    # sombra en la corteza
    sombra = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ImageDraw.Draw(sombra).ellipse([*P(-12, -14), *P(15, 30)], fill=(30, 10, 20, 150))
    img = Image.alpha_composite(img, sombra.filter(ImageFilter.GaussianBlur(2.2 * u)))

    # patas: 3 pares, coxa -> fémur -> tibia -> tarso
    for y_base, f, t in [(-8, (-6, -3), (-3, -4)), (2, (-7, 1), (-3, 4)), (11, (-6, 4), (-2, 5))]:
        for s in (-1, 1):
            x0 = s * 7
            x1, y1 = x0 + s * -f[0], y_base + f[1]
            x2, y2 = x1 + s * -t[0], y1 + t[1]
            x3, y3 = x2 + s * 1.6, y2 + (1.8 if y_base > 0 else -1.8)
            db.line([P(x0, y_base), P(x1, y1), P(x2, y2), P(x3, y3)], fill=patas_col, width=grosor, joint="curve")
            db.ellipse([*P(x1 - 1.1, y1 - 1.1), *P(x1 + 1.1, y1 + 1.1)], fill=patas_col)
    # antenas acodadas con maza
    for s in (-1, 1):
        db.line([P(s * 3, -21), P(s * 7, -26), P(s * 11, -26.5)], fill=patas_col, width=int(1.3 * u), joint="curve")
        db.ellipse([*P(s * 11 - 2.0, -28.6), *P(s * 11 + 2.0, -24.4)], fill=patas_col)
    img = Image.alpha_composite(img, bicho)

    # cabeza, pronoto y élitros con luz desde arriba a la derecha (el sol)
    m_cab = mascara(lambda m: m.ellipse([*P(-5.5, -25), *P(5.5, -15)], fill=255))
    m_pro = mascara(lambda m: m.rounded_rectangle([*P(-10, -18), *P(10, -3)], radius=7 * u, fill=255))
    m_eli = mascara(lambda m: m.rounded_rectangle([*P(-10.5, -4), *P(10.5, 27)], radius=10 * u, fill=255))
    for msk, osc, cla in [(m_cab, "#1a0c0b", "#5a2e22"), (m_pro, "#1c0e0c", "#6e3a28"), (m_eli, "#1e100d", "#7a4430")]:
        img = Image.alpha_composite(img, relleno_con_luz(msk, osc, cla, luz=(0.55, -0.85)))

    dd = ImageDraw.Draw(img)
    # puntuaciones del pronoto
    for _ in range(70):
        x, y = rng.uniform(-8, 8), rng.uniform(-16, -5)
        if (abs(x) / 9.5) ** 2 + ((y + 10.5) / 7) ** 2 < 1:
            r = 0.35 * u
            dd.ellipse([*P(x - 0.25, y - 0.25), *P(x + 0.25, y + 0.25)], fill=(20, 8, 6, 90))
    # estrías de los élitros y sutura
    for xs in (-7.5, -5, -2.5, 2.5, 5, 7.5):
        dd.line([P(xs, -1.5), P(xs * 0.92, 23)], fill=(20, 8, 6, 70), width=max(1, int(0.3 * u)))
    dd.line([P(0, -3.5), P(0, 26)], fill=(255, 170, 140, 110), width=max(1, int(0.6 * u)))
    dd.line([P(-9.4, -3.6), P(9.4, -3.6)], fill=(10, 4, 4, 200), width=max(1, int(0.7 * u)))
    # brillos (luz de borde del sol y reflejo)
    luz = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    dl = ImageDraw.Draw(luz)
    dl.arc([*P(-10.5, -4), *P(10.5, 27)], start=290, end=20, fill=(255, 175, 130, 200), width=int(0.9 * u))
    dl.arc([*P(-10, -18), *P(10, -3)], start=280, end=10, fill=(255, 175, 130, 180), width=int(0.8 * u))
    dl.ellipse([*P(3, 1), *P(6.5, 13)], fill=(255, 210, 180, 60))
    dl.ellipse([*P(2, -15), *P(5.5, -10)], fill=(255, 210, 180, 55))
    img = Image.alpha_composite(img, luz.filter(ImageFilter.GaussianBlur(0.25 * u)))
    # ojos
    for s in (-1, 1):
        dd.ellipse([*P(s * 4.6 - 1.1, -21.5), *P(s * 4.6 + 1.1, -19.3)], fill=(60, 30, 30, 255))

    # --- Acabado lofi: reducir, grano, viñeta, recorte circular ------------------------
    img = img.convert("RGB").resize((TAM, TAM), Image.LANCZOS)
    a = np.asarray(img).astype(np.float32)
    a += rng.normal(0, 6, (TAM, TAM, 1))
    yy, xx = np.mgrid[0:TAM, 0:TAM]
    rr = np.hypot(xx - TAM / 2, yy - TAM / 2) / (TAM / 2)
    a *= np.clip(1 - 0.35 * rr ** 2, 0.6, 1)[:, :, None]
    gris = a.mean(axis=2, keepdims=True)
    a = 0.9 * a + 0.1 * gris + np.array([5, 0, 8])
    final = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).convert("RGBA")
    circulo = Image.new("L", (TAM * 4, TAM * 4), 0)
    ImageDraw.Draw(circulo).ellipse([6, 6, TAM * 4 - 6, TAM * 4 - 6], fill=255)
    final.putalpha(circulo.resize((TAM, TAM), Image.LANCZOS))
    ruta = os.path.join(AQUI, "escarabajo.png")
    final.save(ruta, optimize=True)
    print("Guardado en", ruta)


if __name__ == "__main__":
    main()
