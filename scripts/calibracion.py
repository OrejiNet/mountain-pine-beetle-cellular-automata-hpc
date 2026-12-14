#!/usr/bin/env python3
"""Calibración de (gamma1, phi) por inversión consistente con los datos (problema inverso estocástico).

Es el método que usan Liu y Estep con BET (bet.calculateP.calculateR.invert_to_kde):

    r(lambda) = pi_obs(Q(lambda)) / pi_pred(Q(lambda))
    posterior(lambda) = prior(lambda) * r(lambda)          (prior uniforme)

  - Q(lambda): una estadística del patrón final, promediada sobre réplicas (build/calibrar).
  - pi_pred: densidad de Q bajo el prior, estimada con un KDE gaussiano (regla de Scott,
    como scipy.stats.gaussian_kde) sobre las muestras simuladas.
  - pi_obs: densidad de Q en los datos observados con el ruido del paper: N(0, 0.2^2) en las
    celdas no nulas y N(0, 0.6^2) en sus vecinas, recorte a [0, 1]; KDE sobre las realizaciones.
  - Diagnóstico: el promedio de r sobre las muestras del prior debe ser ~1.

Se calibra por separado con cada estadística (afectadas, densidad, complejidad), como en la
figura 27 del paper. Escribe resultados/calibracion/posterior.json y la figura calibracion(.pdf/.png)
en informe/figuras (y la versión _oscuro para la presentación).

    python scripts/calibracion.py [--sim resultados/calibracion/simulaciones.csv]
"""
import argparse
import csv
import json
import os

import numpy as np

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ESTADISTICAS = ["afectadas", "densidad", "complejidad"]
NOMBRES = {"afectadas": "celdas afectadas", "densidad": "densidad media", "complejidad": "complejidad"}
G1 = (0.6, 1.0)
PHI = (1.0 / 6, 5.0 / 6)
SD_AFECTADAS, SD_VECINAS = 0.2, 0.6

# vecindad hexagonal, igual que include/hexgrid.h (paridad de la columna del mapa)
VEC_PAR = [(-1, 0), (1, 0), (-1, -1), (0, -1), (-1, 1), (0, 1)]
VEC_IMPAR = [(-1, 0), (1, 0), (0, -1), (1, -1), (0, 1), (1, 1)]


def vecinos(i, j, filas, cols):
    for di, dj in (VEC_IMPAR if j % 2 else VEC_PAR):
        a, b = i + di, j + dj
        if 0 <= a < filas and 0 <= b < cols:
            yield a, b


def estadisticas(d):
    """Mismas definiciones que src/patron.c: (afectadas, densidad media, complejidad)."""
    filas, cols = d.shape
    m = d > 0
    na = int(m.sum())
    if na == 0:
        return 0, 0.0, 0.0
    nv = sum(int(m[a, b]) for i, j in zip(*np.nonzero(m)) for a, b in vecinos(i, j, filas, cols))
    return na, float(d.sum()) / (filas * cols), (6.0 * na - nv) / na


def realizaciones_observadas(d, n, semilla):
    """Estadísticas de n versiones con ruido del dato observado (ruido del paper, §4.3.2)."""
    filas, cols = d.shape
    m = d > 0
    vec = np.zeros_like(m)
    for i, j in zip(*np.nonzero(m)):
        for a, b in vecinos(i, j, filas, cols):
            vec[a, b] |= not m[a, b]
    rng = np.random.default_rng(semilla)
    out = np.empty((n, 3))
    for k in range(n):
        x = d.copy()
        x[m] += rng.normal(0.0, SD_AFECTADAS, m.sum())
        x[vec] += rng.normal(0.0, SD_VECINAS, vec.sum())
        out[k] = estadisticas(np.clip(x, 0.0, 1.0))
    return out


class KDE1:
    """KDE gaussiano 1D con ancho de banda de Scott (= scipy.stats.gaussian_kde por defecto)."""

    def __init__(self, x, pesos=None):
        self.x = np.asarray(x, float)
        self.w = np.ones_like(self.x) if pesos is None else np.asarray(pesos, float)
        self.w = self.w / self.w.sum()
        neff = 1.0 / np.sum(self.w ** 2)
        media = np.sum(self.w * self.x)
        sd = np.sqrt(np.sum(self.w * (self.x - media) ** 2) / (1 - np.sum(self.w ** 2)))
        self.h = sd * neff ** (-1.0 / 5)

    def __call__(self, y):
        y = np.atleast_1d(np.asarray(y, float))
        z = (y[:, None] - self.x[None, :]) / self.h
        return (np.exp(-0.5 * z * z) @ self.w) / (self.h * np.sqrt(2 * np.pi))


def razon(q_pred, q_obs):
    """r = pi_obs(q) / pi_pred(q) en cada muestra (0 donde pi_obs es 0; nunca NaN)."""
    pred = KDE1(q_pred)(q_pred)
    obs = KDE1(q_obs)(q_pred)
    return np.divide(obs, pred, out=np.zeros_like(obs), where=pred > 0)


def kde2_ponderado(x, y, w, gx, gy):
    """Densidad 2D del posterior en una grilla (KDE gaussiano producto, Scott en 2D)."""
    w = w / w.sum()
    neff = 1.0 / np.sum(w ** 2)
    f = neff ** (-1.0 / 6)
    hx = f * np.sqrt(np.cov(x, aweights=w)); hy = f * np.sqrt(np.cov(y, aweights=w))
    zx = (gx[:, None] - x[None, :]) / hx
    zy = (gy[:, None] - y[None, :]) / hy
    return (np.exp(-0.5 * zy * zy) * w) @ np.exp(-0.5 * zx * zx).T / (2 * np.pi * hx * hy)


def error_estandar_media(x, n_boot=2000, rng=None):
    """Error estándar de la media de x por bootstrap (incertidumbre Monte Carlo de E[r])."""
    rng = rng or np.random.default_rng(0)
    idx = rng.integers(0, x.size, (n_boot, x.size))
    return float(x[idx].mean(1).std(ddof=1))


def resumen(par, w):
    """Media y cuantiles 5/50/95 % ponderados; None si ninguna muestra tiene peso."""
    if not np.any(w > 0):
        return None
    w = w / w.sum()
    orden = np.argsort(par)
    acum = np.cumsum(w[orden])
    cuantil = lambda q: float(par[orden][np.searchsorted(acum, q)])
    return {"media": float(np.sum(w * par)), "q05": cuantil(0.05), "q50": cuantil(0.5), "q95": cuantil(0.95)}


def graficar(sim, pesos, salida, tema):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    oscuro = tema == "oscuro"
    fondo, texto, texto2 = ("#221a3d", "#f6ece6", "#cdbcd9") if oscuro else ("white", "#1f1f1f", "#5c5c5c")
    cmap = "Blues_r" if oscuro else "Blues"
    plt.rcParams.update({"font.size": 10, "figure.facecolor": fondo, "axes.facecolor": fondo,
                         "savefig.facecolor": fondo, "text.color": texto, "axes.labelcolor": texto,
                         "xtick.color": texto2, "ytick.color": texto2, "axes.edgecolor": texto2,
                         "axes.titlecolor": texto})
    g1, phi = sim["gamma1"], sim["phi"]
    gx = np.linspace(*G1, 120); gy = np.linspace(*PHI, 120)
    fig, ejes = plt.subplots(1, 3, figsize=(13, 4.1), sharey=True)
    for ax, est in zip(ejes, ESTADISTICAS):
        z = kde2_ponderado(g1, phi, pesos[est], gx, gy)
        cs = ax.contourf(gx, gy, z, levels=12, cmap=cmap)
        ax.set_title(NOMBRES[est])
        ax.set_xlabel("γ₁")
        ax.axhline(1 / 3, color=texto2, lw=1, ls=":")
        fig.colorbar(cs, ax=ax, fraction=0.046, pad=0.03, label="densidad posterior")
    ejes[0].set_ylabel("φ")
    ejes[0].text(G1[0] + 0.01, 1 / 3 + 0.01, "φ = 1/3 (Tabla 2)", color=texto2, fontsize=8)
    nombre = "calibracion" + ("_oscuro" if oscuro else "")
    for ext in ("pdf", "png"):
        fig.savefig(os.path.join(salida, f"{nombre}.{ext}"), bbox_inches="tight", dpi=200)
    plt.close(fig)


def calibrar(sim, obs):
    """Pesos r por estadística y resumen del posterior (dict serializable a JSON)."""
    pesos, res = {}, {}
    for c, est in enumerate(ESTADISTICAS):
        r = razon(sim[est], obs[:, c])
        pesos[est] = r
        neff = float(r.sum() ** 2 / np.sum(r ** 2)) if r.sum() > 0 else 0.0
        res[est] = {"E_r": float(r.mean()), "E_r_se": error_estandar_media(r), "muestras_efectivas": neff,
                    "gamma1": resumen(sim["gamma1"], r), "phi": resumen(sim["phi"], r),
                    "pred_rango": [float(sim[est].min()), float(sim[est].max())]}
        p = res[est]
        if p["phi"] is None:
            print(f"{est:12s} E[r]={p['E_r']:.3f}  sin muestras consistentes con los datos")
            continue
        print(f"{est:12s} E[r]={p['E_r']:.3f}±{p['E_r_se']:.3f}  n_ef={neff:6.1f}  "
              f"gamma1 {p['gamma1']['q50']:.3f} [{p['gamma1']['q05']:.3f}, {p['gamma1']['q95']:.3f}]  "
              f"phi {p['phi']['q50']:.3f} [{p['phi']['q05']:.3f}, {p['phi']['q95']:.3f}]")
    return pesos, res


def leer_sim(ruta):
    with open(ruta) as f:
        filas = list(csv.DictReader(f))
    return {k: np.array([float(r[k]) for r in filas]) for k in ["gamma1", "phi"] + ESTADISTICAS}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sim", default=os.path.join(RAIZ, "resultados", "calibracion", "simulaciones.csv"))
    ap.add_argument("--obs", default=os.path.join(RAIZ, "datos", "fig26_observado.csv"))
    ap.add_argument("--realizaciones", type=int, default=10000)
    ap.add_argument("--semilla", type=int, default=20261212)
    ap.add_argument("--figuras", default=os.path.join(RAIZ, "informe", "figuras"))
    ap.add_argument("--posterior", default=os.path.join(RAIZ, "resultados", "calibracion", "posterior.json"))
    ap.add_argument("--sensibilidad", nargs="*", metavar="ANIOS",
                    help="en vez de la calibración principal, resume los pilotos piloto_T<ANIOS>.csv "
                         "en sensibilidad_T.csv")
    a = ap.parse_args()

    d = np.loadtxt(a.obs, delimiter=",")
    obs = realizaciones_observadas(d, a.realizaciones, a.semilla)

    if a.sensibilidad:
        carpeta = os.path.dirname(a.posterior)
        ruta = os.path.join(carpeta, "sensibilidad_T.csv")
        with open(ruta, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["anios", "estadistica", "E_r", "E_r_se", "n_ef", "phi_q50", "phi_q05", "phi_q95"])
            for T in a.sensibilidad:
                print(f"T = {T}")
                _, res = calibrar(leer_sim(os.path.join(carpeta, f"piloto_T{T}.csv")), obs)
                for est, p in res.items():
                    ph = p["phi"] or {"q50": float("nan"), "q05": float("nan"), "q95": float("nan")}
                    w.writerow([T, est, f"{p['E_r']:.4f}", f"{p['E_r_se']:.4f}", f"{p['muestras_efectivas']:.1f}",
                                f"{ph['q50']:.4f}", f"{ph['q05']:.4f}", f"{ph['q95']:.4f}"])
        print(f"escrito {ruta}")
        return

    sim = leer_sim(a.sim)
    pesos, res = calibrar(sim, obs)
    salida = {"muestras": int(sim["phi"].size), "realizaciones": a.realizaciones,
              "observado_sin_ruido": dict(zip(ESTADISTICAS, map(float, estadisticas(d)))),
              "observado_media": dict(zip(ESTADISTICAS, map(float, obs.mean(0)))), "por_estadistica": res}
    with open(a.posterior, "w") as f:
        json.dump(salida, f, indent=2)
    os.makedirs(a.figuras, exist_ok=True)
    for tema in ("claro", "oscuro"):
        graficar(sim, pesos, a.figuras, tema)
    print(f"escrito {a.posterior} y {a.figuras}/calibracion(.pdf/.png, _oscuro)")


if __name__ == "__main__":
    main()
