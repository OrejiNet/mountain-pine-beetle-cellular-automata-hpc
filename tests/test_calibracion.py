#!/usr/bin/env python3
"""Tests de scripts/calibracion.py (inversión consistente con los datos)."""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts"))
import calibracion as c  # noqa: E402

fallas = 0


def prueba(nombre, cond, detalle=""):
    global fallas
    print(("OK    " if cond else "FALLA ") + "calibracion_" + nombre + ("" if cond else f": {detalle}"))
    fallas += not cond


rng = np.random.default_rng(1)

# 1. si los datos vienen de la misma distribución que la predicción, r ~ 1 y E[r] ~ 1
q = rng.normal(0, 1, 4000)
r = c.razon(q, rng.normal(0, 1, 4000))
prueba("misma_distribucion", abs(r.mean() - 1) < 0.05 and np.percentile(np.abs(r - 1), 50) < 0.15,
       f"E[r]={r.mean():.3f}")

# 2. muestras lejos del soporte observado: r = 0, nunca NaN
r = c.razon(np.r_[rng.normal(0, 1, 500), [50.0]], rng.normal(0, 0.1, 500))
prueba("fuera_de_soporte", np.all(np.isfinite(r)) and r[-1] == 0.0, str(r[-1]))

# 3. el KDE integra 1 y su ancho es el de Scott
x = rng.normal(0, 2, 1000)
k = c.KDE1(x)
y = np.linspace(-15, 15, 3001)
prueba("kde_integra_1", abs(np.trapezoid(k(y), y) - 1) < 1e-3)
prueba("kde_scott", abs(k.h - x.std(ddof=1) * 1000 ** -0.2) < 1e-12, f"h={k.h}")

# 4. las estadísticas coinciden con src/patron.c (mismos casos que test_modelo.c)
d = np.zeros((6, 5)); d[3, 2] = 0.5
prueba("patron_una_celda", c.estadisticas(d) == (1, 0.5 / 30, 6.0), str(c.estadisticas(d)))
d = np.zeros((6, 6)); d[3, 2] = 0.5; d[2, 2] = 0.4
prueba("patron_dos_vecinas", c.estadisticas(d)[2] == 5.0)
d = np.zeros((4, 4)); d[0, 0] = 1.0
prueba("patron_borde", c.estadisticas(d)[2] == 6.0)
prueba("patron_vacio", c.estadisticas(np.zeros((3, 3))) == (0, 0.0, 0.0))

# 5. columnas impares bajadas: (2,1) es vecina de (3,2)? columna 1 impar -> vecinos (i+1, j±1)
d = np.zeros((6, 6)); d[2, 1] = 0.5; d[3, 2] = 0.5
prueba("paridad_hex", c.estadisticas(d)[2] == 5.0, str(c.estadisticas(d)))

# 6. error estándar bootstrap de E[r]: para datos iid ~ sd/sqrt(n)
x = rng.exponential(1.0, 2000)
se = c.error_estandar_media(x, rng=np.random.default_rng(3))
prueba("bootstrap_se", abs(se - x.std() / np.sqrt(x.size)) < 0.15 * x.std() / np.sqrt(x.size), f"se={se}")

# 7. si todos los r son 0 (dato fuera del alcance del modelo), resumen no se cae
prueba("todo_cero", c.resumen(np.array([0.1, 0.2]), np.zeros(2)) is None)

sys.exit(fallas)
