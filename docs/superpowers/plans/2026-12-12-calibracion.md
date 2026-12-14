# Calibración con la imagen aérea — plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Steps use `- [ ]`.

**Goal:** posterior de (γ₁, φ) por inversión consistente con los datos contra la figura 26 del paper.
**Architecture:** C para las simulaciones en paralelo (`calibrar`), Python/numpy para datos e inversión.
**Spec:** docs/superpowers/specs/2026-12-12-calibracion-design.md

## Global Constraints
- C11, `-Wall -Wextra` sin advertencias; textos en español; resultado independiente del número de hebras.
- Dominio γ₁ ∈ [0,6; 1], φ ∈ [1/6; 5/6]; γ₂ = 0,8; ρ = 1/3; 30×30; 1000 × 50.

## Review Focus
1. Patrón vacío (Na = 0) → complejidad 0, sin división por cero.
2. calibrar con 1 y 4 hebras → CSV idéntico.
3. p_S > 1 sólo con `ps_saturado`; el simulador normal sigue rechazando φ + ρ > 1.
4. Muestras cuyo Q cae fuera del soporte observado → r = 0, no NaN.
5. Celdas del borde en la complejidad: el exterior no cuenta como vecino afectado.

### Task 1: `ps_saturado` en Params
- Test `params_ps_saturado`: φ = 5/6, ρ = 1/3 se rechaza por defecto y se acepta con `ps_saturado = 1`.

### Task 2: estadísticas del patrón (`include/patron.h`, `src/patron.c`)
- `void patron_estadisticas(const Grilla *P, int *afectadas, double *densidad_media, double *complejidad);`
- Tests: vacío → (0, 0, 0); una celda 0,5 → (1, 0,5/(f·c), 6); dos vecinas → complejidad 5;
  celda en el borde → 6 (el exterior no cuenta).

### Task 3: `apps/calibrar.c`
- Opciones: `--muestras K --replicas R --anios T --foco FILA,COL --semilla S --salida archivo.csv`
  (+ `--filas/--cols`, por defecto 30). Muestras uniformes en el dominio, sorteadas con el RNG por contador.
- CSV: `k,gamma1,phi,afectadas,densidad,complejidad` (promedios sobre réplicas) + tiempo total en stderr.
- Test (tests/test_cli.sh): mismo CSV con OMP_NUM_THREADS=1 y 4.

### Task 4: datos observados (`scripts/datos_fig26.py`)
- Extrae la figura del PDF (`pdfimages`), digitaliza 30×30, escribe `datos/fig26_observado.csv`,
  `datos/fig26_mascara.csv` y una figura de control. Comprobación: 260 celdas afectadas.

### Task 5: piloto para T y corrida completa
- Piloto 100 × 10 con T ∈ {50, 60, 70, 80}; elegir T con la mediana de afectadas cerca de 260 y el
  observado dentro del rango. Corrida 1000 × 50; tiempos con 1 y 4 hebras en el piloto (speedup).

### Task 6: inversión (`scripts/calibracion.py`)
- KDE 1D (Scott), r, E[r], resumen JSON, figura tipo 27 (3 paneles) en tema claro y oscuro.
- Test: con Q sintético donde π_obs = π_pred, todos los r ≈ 1 y E[r] ≈ 1.

### Task 7: informe, presentación, verificación
- Sección "Calibración" en el informe con macros generadas; una diapositiva; README; suite completa.
