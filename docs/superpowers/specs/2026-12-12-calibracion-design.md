# Calibración con la imagen aérea (problema inverso estocástico) — diseño

Aprobado por Pablo el 2026-12-12: método del paper, opción 1 (foco pequeño en el centro del patrón,
más años), dominio de φ de los autores.

## Intención
Cerrar el único ítem del plan original que quedó pendiente: calibrar γ₁ y φ contra datos reales, con el
mismo método que usaron Liu y Estep (§4.3.2), y comparar con su figura 27. De paso es el experimento
"vergonzosamente paralelo" del laboratorio: miles de simulaciones independientes repartidas entre hebras.

## Lo que se averiguó (referencias)
- El paper cita el enfoque teórico de la medida [72–74], pero el código de los autores
  (github.com/liu-yanjun-dev/MPB-Infestation, `Calibration - python`) usa `bet.calculateP.calculateR.invert_to_kde`
  de BET 3.0, que es la **inversión consistente con los datos por cociente de densidades**:
  r(λ) = π_obs(Q(λ)) / π_pred(Q(λ)), posterior = prior · r, KDE gaussiano (regla de Scott), diagnóstico E[r] ≈ 1.
- Dominio del código: γ₁ ∈ [0,6; 1], φ ∈ [1/6; 5/6]; fijos γ₂ = 0,8, ρ = 1/3, b, d, C, N, M de la Tabla 3.
- 1000 muestras × 50 réplicas; grilla 30×30 (el código divide por 900; la figura 26 es de 30×30).
- ScienceBase no responde desde la máquina; el panel derecho de la figura 26 (CC BY 4.0) es la grilla
  procesada por los autores, en el mapa de colores *parula*: se digitaliza (celda azul = pino muerto).
  260 celdas afectadas de 900, tocando el borde izquierdo.

## Decisiones
1. **Datos observados**: digitalización del panel derecho de la figura 26. Máscara = celdas azules.
   Densidad de una celda afectada = 1 − g, con g el gris interpolado linealmente entre el color medio de
   las celdas azules (gris del rojo del mapa) y el de las verdes (gris del fondo del mapa).
   Ruido del paper: N(0; 0,2²) en celdas no nulas y N(0; 0,6²) en sus vecinas; recorte a [0, 1].
   10 000 realizaciones con ruido → distribución observada de cada estadística.
2. **Estadísticas** (paper §3.3/§4.3.1), una calibración por cada una:
   afectadas = #celdas con densidad > 0; densidad media = suma / (filas·cols);
   complejidad = (6·Na − Σ vecinos afectados) / Na (0 si Na = 0).
3. **Condición inicial (opción 1)**: foco de 7 celdas (centro + 6 vecinas hexagonales, densidad 0,5) en
   el centroide del patrón observado; **años T** elegidos con una corrida piloto para que el rango del
   modelo cubra las 260 celdas observadas (el paper dice sólo "varios años después del inicio").
4. **φ + ρ > 1** se permite sólo en la calibración (opción `ps_saturado` en Params): p_S > 1 significa
   supervivencia segura, como hace el sorteo `u < p_S`. El simulador normal sigue rechazándolo.
5. **Paralelismo**: `apps/calibrar.c`, `#pragma omp parallel for schedule(dynamic)` sobre las muestras,
   cada simulación en serie (sin anidar). Semilla de la réplica r de la muestra k: base + k·R + r, así el
   resultado no depende del número de hebras (test).
6. **Inversión**: `scripts/calibracion.py` con KDE gaussiano 1D propio en numpy (regla de Scott, como
   `gaussian_kde`), pesos r, diagnóstico E[r], mapa de calor ponderado de (γ₁, φ) y marginales.

## No-objetivos
Reproducir exactamente los números del paper (su modelo de vecindades no locales es distinto); calibrar
más de dos parámetros; usar BET como dependencia.

## Costo y orden de recortes
~8–11 h de trabajo + ~1 h de cómputo. Si falta tiempo: bajar a 500 × 20 réplicas.
