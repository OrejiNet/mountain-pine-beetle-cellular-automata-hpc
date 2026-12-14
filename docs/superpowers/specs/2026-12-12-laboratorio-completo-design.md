# Diseño: laboratorio completo (modelo, paralelización, mediciones, informe, presentación)

Fecha: 2026-12-12 · Equipo: Cristopher Angulo, Estrella Parraguez, Pablo Figueroa

## Intención

Terminar el laboratorio de Computación Paralela (USACH) a partir del esqueleto del repo: el
autómata celular estocástico de Liu & Estep (2025) en C, paralelizado con **BSPlib (BSPonMPI) +
OpenMP**, medido en la máquina local y documentado en un informe y una presentación.

Lo que se evalúa: **informe, presentación y mediciones de rendimiento**. El código tiene que
estar bien porque sostiene las tres cosas, pero el valor final está en que las mediciones sean
correctas y estén bien explicadas.

## Objetivos

1. Simulador secuencial de referencia, correcto y reproducible (misma semilla → mismo resultado).
2. Versión OpenMP con resultado **idéntico bit a bit** al secuencial, para cualquier número de hebras.
3. Versión BSP (BSPonMPI) con diseño A (halo 1, 2 superpasos/año) y diseño B (halo ancho,
   1 superpaso/año), también idéntica al secuencial, y versión híbrida BSP + OpenMP.
4. Los 8 tests de `tests/test_modelo.c` activos y pasando, más los que se agreguen.
5. Mediciones: escalamiento fuerte (OpenMP, BSP, híbrido), G y L de la máquina, A contra B,
   desbalance de carga (bosque parejo contra foco; `static` contra `dynamic`).
6. Informe en LaTeX con modelo, diseño paralelo, análisis de costo BSP, resultados y discusión.
7. Presentación HTML existente ampliada con implementación y resultados.

## No objetivos

- Calibración con la imagen aérea real (ScienceBase): queda como trabajo futuro. Sí se deja
  `inicial_desde_csv` funcionando para poder cargar un mapa.
- Vecindades de interacción no locales del paper (ver decisión 1).
- Ejecución en clúster: todo es local.

## Anti-objetivos (fallaría aunque "funcione")

- Resultados paralelos que difieran del secuencial: invalidan las comparaciones.
- Curvas de speedup medidas con más procesos/hebras que núcleos, o con hebras amontonadas en un
  núcleo por el *binding* de `mpirun`, presentadas como si fueran válidas.
- Usar otra biblioteca BSP distinta de BSPonMPI sin avisar (el profesor pidió BSPonMPI).

## Restricciones

- **Entrega: 21 de diciembre de 2026.** Si falta tiempo, se recorta en este orden: (1) experimento
  static/dynamic, (2) A vs B sin inclusión, (3) híbrido 1×4. Nunca se recortan la consistencia
  con el secuencial ni el escalamiento OpenMP/BSP.
- **Informe con la plantilla USACH/DIINF** (logos ya en `docs/img/`).
- **Presentación de ~15 minutos** (unas 15–18 diapositivas en total, incluidas las actuales).

- C11, GCC 15.2, Ubuntu 26.04 en WSL2. OpenMP de GCC.
- Máquina: i7-11370H, **4 núcleos físicos / 8 hebras**. Escalamiento limpio hasta 4; 8 se
  reporta aparte como hyperthreading.
- BSPonMPI sobre OpenMPI. OpenMPI se instala con `sudo apt install openmpi-bin libopenmpi-dev`
  (lo corre el usuario: no hay sudo sin contraseña). BSPonMPI se compila desde el código fuente
  en el directorio del usuario (`~/opt/bsponmpi`), sin sudo. *(Mi decisión:)* se usa la versión
  1.x de W. Suijlen en GitHub (implementa BSPlib estándar con `bsp_move`, `bsp_hpput`, etc.); si
  no compila, la 0.x de SourceForge. Las tareas BSP esperan a que OpenMPI esté instalado.
- Se trabaja en el clon del repo del equipo en `Lab 2/` (rama `main` local o una rama de trabajo),
  con commits locales; no se hace `push` sin que el usuario lo pida.

## Enfoques considerados (biblioteca BSP)

| Enfoque | A favor | En contra |
|---|---|---|
| **A. BSPonMPI sobre OpenMPI** (elegido) | Es lo que pidió el profesor; procesos reales (memoria distribuida) | Biblioteca vieja: riesgo de compilación con GCC 15 |
| B. MulticoreBSP for C | Moderna, fácil de instalar | Procesadores BSP = hebras; se aleja de lo pedido |
| C. BSPonMPI o capa propia sobre MPI | Sin riesgo de bloqueo | No es lo pedido |

**Elegido: A**, por decisión del usuario ("es lo que solicitó el profesor"). Si BSPonMPI no
compila tal cual, se parchea lo mínimo para que compile (flags como `-std=gnu99`, ajustes de
cabeceras) y se documenta; no se cambia de biblioteca sin volver a preguntar.

## Decisiones del modelo (propuestas mías, a confirmar por el equipo)

Revisando el paper aparecieron diferencias con lo que suponía el esqueleto. Las marco con ⚠.

1. **Vecindad local de 7 celdas** (la celda y sus 6 vecinas) en vez de las "vecindades de
   interacción" del paper, que agrupan celdas separadas por hasta dos vacías y pueden cruzar todo
   el mapa. Con la vecindad local el problema es un stencil y sirven los halos. Se documenta la
   diferencia en el informe.
2. **Inclusión estocástica: sí, como en el paper, con opción para apagarla.** Es local:
   `p_I = w/(1+w) · d_max`, con `w` = vecinas afectadas (+1 si la celda está afectada) y
   `d_max` = máxima diferencia de densidad con las 6 vecinas. Sólo las celdas incluidas emiten o
   reciben. Saber si una celda de halo está incluida exige `P` una fila más allá, así que la
   inclusión agrega una fila al halo de `P` en ambos diseños: **A usa 1 + inc filas y B usa
   2 + inc filas** (inc = 1 con inclusión). El ancho del halo queda parametrizado. *(Mi decisión.)*
   Las mediciones base van **con inclusión** (como el paper); A contra B se mide también sin ella.
3. ⚠ **Supervivencia como en el paper:** se sortea para toda celda incluida **no contribuyente**
   que recibe algo (esté vacía o no). Si el sorteo falla, la celda queda en 0. El esqueleto lo
   aplicaba sólo a celdas vacías. Queda como opción `--supervivencia paper|nuevas`, con `paper`
   por defecto, por si el equipo prefiere la otra. *(Mi decisión.)*
4. ⚠ **Fórmula de `p_S` corregida:** el paper usa `p_S = φ + ρ·(4/π)·arctan(π)`, con
   `φ + ρ ≤ 1` (el esqueleto omitía el `4/π`). Como en el ejemplo del paper (§2.1.8), `π` es la
   densidad que tendría la celda después de recibir. La validación pasa a ser `φ + ρ ≤ 1`.
5. **Redondeo:** `X(0) = round(π · C)`.
6. **Estacionalidad: no.** El paper no la usa en las simulaciones de la Tabla 2.

### Reglas del año, en forma local (gather)

Notación: `V(x)` = vecindad de 7 celdas de `x`; `I(x)` = 1 si `x` está incluida.

1. **Microescala** (en sitio, sobre `P`): M réplicas de N pasos; en cada paso un solo
   `u ~ U(0,1)`: nace si `u < b·n(1−n/C)/N`, muere si `u < b·n(1−n/C)/N + d·n/N`. Las celdas con
   `n = 0` se saltan.
2. **Emisión** (lee `P` con halo, escribe `E` y `S`): para cada `x` incluida, `π̄(x)` = media de
   `P` sobre las celdas incluidas de `V(x)`; si `P(x) ≥ π̄(x)` y `P(x) > 0`,
   `E(x) = γ1·(P(x) − π̄(x))`; si no, 0. `S(x) = γ2·E(x) / (nº de incluidas en V(x))` es lo que
   `x` le entrega a cada incluida de su vecindad.
3. **Actualización** (lee `P`, `E`, `S` con halo, escribe `Pn`): `llegada(x) = Σ_{k∈V(x)} S(k)`
   si `x` está incluida (si no, 0).
   - contribuyente (`E(x) > 0`): `Pn = P − E + llegada`
   - no contribuyente con `llegada > 0`: con prob. `p_S(P + llegada)` → `Pn = P + llegada`; si
     no, `Pn = 0`
   - resto: `Pn = P`
   - al final `Pn = min(Pn, 1)`

`I(x)` se calcula con el RNG por contador desde `P` después de la microescala, así que cualquier
procesador que tenga las filas necesarias obtiene el mismo valor.

## Diseño de la implementación

- **Grilla:** arreglo plano con `halo` filas de relleno arriba y abajo y 1 columna de relleno a
  cada lado. Acceso con macro `IDX(g,i,j)` en coordenadas con relleno.
- **Vecindad hexagonal (corrige el bug de paridad):** columnas impares *del mapa* desplazadas
  media celda hacia abajo. Como la columna con relleno es `j+1`, la paridad se toma de la columna
  del mapa (`jc - 1`), nunca de la con relleno.
- **RNG:** SplitMix64 sobre `(semilla, año, celda global, flujo)`; U(0,1) con los 53 bits altos.
  Flujos: microescala `réplica·N + paso`; inclusión `M·N`; supervivencia `M·N + 1`; condiciones
  iniciales usan año = −1.
- **OpenMP:** `#pragma omp parallel for` por filas en cada regla; `schedule` configurable
  (`static`/`dynamic`) por opción para el experimento de desbalance.
- **Estadísticas deterministas:** población e infestadas se suman por fila en un arreglo y luego
  en serie en orden fijo (nada de `reduction` sobre doubles), así coinciden entre configuraciones.
- **BSP:** reparto por bloques de filas lo más parejo posible; halos con **BSMP**
  (`bsp_send` + `bsp_qsize`/`bsp_get_tag`/`bsp_move`), lo más parecido al pseudocódigo del curso.
  Ninguna llamada `bsp_*` dentro de una región `omp parallel`.
  - Diseño A: superpaso 1 = microescala + envío de `1 + inc` filas de `P`; superpaso 2 = inclusión
    y emisión + envío de 1 fila de `S`; actualización.
  - Diseño B: un superpaso por año que intercambia `halo_B = 2 + inc` filas de `P`; cada procesador recalcula microescala, inclusión y emisión en las filas de
    halo que necesita. Exige `filas propias ≥ halo_B` por procesador.
  - El procesador 0 junta la grilla final y las series con `bsp_put`/`bsp_send` al terminar.
  - Por procesador y superpaso se registran `w` (cómputo), `h` (doubles enviados) y la espera en
    `bsp_sync()`.
- **Correcciones del Makefile:** `CC = gcc`, `-fopenmp` separado de `CFLAGS` (no se pierde si
  alguien redefine `CFLAGS`), quitar `-Wno-unused-parameter` al terminar, objetivo `make bsp`
  apuntando a `~/opt/bsponmpi`.
- **Notación:** en docs e informe las columnas se llaman `n` (o `cols`); `C` queda sólo para la
  capacidad de carga. Costos (h en doubles): `T_A = w_micro + w_disp + 2(1+inc)n·G + 2n·G + 2L`,
  `T_B = w' + 2(2+inc)n·G + L`.

## Tests

Los 8 planificados, más:
- `paridad_hex`: los vecinos de celdas concretas coinciden con la figura 2 del paper.
- `conservacion`: sin inclusión, sin pérdida (γ2 = 1, φ = 1, ρ = 0) y lejos del borde, la
  dispersión conserva la masa.
- Los tests de BSP corren con `mpirun -np 2` y `-np 3` (objetivo `make test-bsp`) y comparan la
  grilla final con la secuencial bit a bit, para A y B.

## Experimentos

Configuración base: grilla 512×512, 10 años, bosque infestado (carga pareja), semilla fija;
cada punto = mediana de 5 repeticiones. Tiempos con `omp_get_wtime()` / `bsp_time()`.

1. Escalamiento fuerte OpenMP: 1, 2, 4 hebras (+ 8 marcado como HT).
2. Escalamiento fuerte BSP: p = 1, 2, 4 (1 hebra cada uno).
3. Híbrido con 4 núcleos: 4×1, 2×2, 1×4 (`mpirun --bind-to none -x OMP_NUM_THREADS` o
   `--map-by slot:PE=k`; se verifica que las hebras usen núcleos distintos).
4. G y L: programa de prueba con BSPonMPI (h-relaciones crecientes, ajuste lineal).
5. Diseño A contra B, y predicción del modelo de costo BSP contra lo medido.
6. Desbalance: bosque parejo contra foco central; `static` contra `dynamic`; `w` y espera en la
   barrera por procesador. El reparto cíclico de filas se descarta y se explica por qué
   (cada fila necesitaría halos de otros procesadores).
7. Gráficos con `scripts/graficar.py`: mapa hexagonal, series, speedup/eficiencia, A vs B,
   desbalance.

## Entregables

- Código completo en `src/`, `apps/`, `tests/`, `scripts/`; `make`, `make test`, `make bsp`,
  `make test-bsp`.
- `informe/` con LaTeX (`latexmk`), figuras generadas por los scripts.
- `docs/presentacion/index.html` ampliada con implementación y resultados.
- README y `docs/` actualizados (estado, decisiones tomadas, cómo reproducir las mediciones).

## Queda a criterio del implementador

Tamaños exactos de grilla y años si 512×512 resulta muy rápido o muy lento (apuntar a 5–30 s
secuencial por corrida), estructura interna de funciones auxiliares, formato exacto de los CSV,
estilo de los gráficos.
