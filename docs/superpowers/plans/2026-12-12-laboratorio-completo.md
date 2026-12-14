# Laboratorio completo — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implementar el autómata de Liu & Estep (2025) en C con OpenMP y BSPonMPI (diseños A y B), medir su rendimiento en la máquina local y producir informe (plantilla USACH/DIINF) y presentación de ~15 min.

**Architecture:** Una sola implementación de las reglas (`src/reglas.c`) que trabaja sobre rangos de filas con relleno; el simulador secuencial/OpenMP y el BSP la llaman con distintos rangos y anchos de halo. Todo el azar sale de un RNG por contador indexado por (semilla, año, celda global, flujo), y todas las sumas globales se hacen por fila y luego en serie en orden fijo, así las tres versiones dan resultados idénticos bit a bit.

**Tech Stack:** C11, GCC 15.2, OpenMP, OpenMPI + BSPonMPI 1.x (W. Suijlen, GitHub) en `~/opt/bsponmpi`, Python 3 (numpy, matplotlib), LaTeX (`latexmk`).

**Spec:** `docs/superpowers/specs/2026-12-12-laboratorio-completo-design.md`

## Global Constraints

- Entrega 21-12-2026. Orden de recorte si falta tiempo: static/dynamic → A vs B sin inclusión → híbrido 1×4. Nunca se recorta consistencia ni escalamiento OpenMP/BSP.
- `-std=c11 -O2 -Wall -Wextra`, compilación sin advertencias (se quita `-Wno-unused-parameter` en la tarea 7).
- Prohibido `rand()`, `clock()` y `reduction(+:...)` sobre doubles en estadísticas.
- Ninguna llamada `bsp_*` dentro de una región `omp parallel`.
- Las columnas de la grilla se llaman `cols`/`n` en código y docs; `C` es sólo la capacidad de carga.
- Parámetros por defecto (Tabla 2): b=1.0, d=0.2, C=100, N=100, M=20, γ1=0.8, γ2=0.8, φ=1/3, ρ=1/3, semilla 12345; `inclusion=1`, `supervivencia_paper=1`.
- `p_S(x) = φ + ρ·(4/π)·atan(x)`, validación `φ + ρ ≤ 1`.
- Halo de `P`: diseño A y secuencial `1 + inc`; diseño B `2 + inc` (inc = `p->inclusion`).
- Experimentos: p × hebras ≤ 4 (núcleos físicos); 8 hebras sólo marcado como HT. Mediana de 5 repeticiones.
- Commits locales en `Lab 2/` (clon del repo del equipo), sin `push`. Mensajes terminan con `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Textos para usuarios (docs, informe, presentación, mensajes del programa) en español.

## Review Focus

1. Número de filas no divisible por p (p.ej. 50 filas, 3 procesadores) → resultado idéntico al secuencial. *Test en tarea 9.*
2. Procesador con menos filas que el halo del diseño B (p.ej. 5 filas, p=3, inc=1) → `simular_bsp` termina con mensaje claro, sin colgarse ni leer fuera. *Test en tarea 10.*
3. Grillas degeneradas (1×1, 1×7, 7×1) → corren sin leer fuera del arreglo (correr con `-fsanitize=address`). *Test en tarea 6.*
4. CSV inicial con dimensiones distintas a `--filas/--cols` o valores fuera de [0,1] → error con mensaje, código ≠ 0. *Test en tarea 7.*
5. Más hebras que filas (`OMP_NUM_THREADS=8`, grilla 3×50) → mismo resultado que con 1 hebra. *Test en tarea 6.*

---

## Fase 1 — Modelo secuencial + OpenMP

### Task 1: Makefile, parámetros y grilla

**Files:**
- Modify: `Makefile`, `include/params.h`, `src/params.c`, `include/grilla.h`, `src/grilla.c`, `tests/test_modelo.c`

**Interfaces:**
- Produces:
  - `Params` gana `int inclusion; int supervivencia_paper; int schedule_dinamico;` (por defecto 1, 1, 0 en `PARAMS_POR_DEFECTO`).
  - `int params_validar(const Params *p)`: 0 si válido; si no, imprime motivo en `stderr` y devuelve 1. Reglas: `filas,cols,anios ≥ 1`; `C,N,M ≥ 1`; `γ1,γ2 ∈ [0,1]`; `φ,ρ ≥ 0` y `φ+ρ ≤ 1`; `b·C/(4N) + d·C/N ≤ 1`.
  - `typedef struct { int filas, cols, halo, ancho; double *v; } Grilla;` con `ancho = cols + 2`, total `(filas + 2*halo) * ancho`.
  - `#define IDX(g,i,j) ((size_t)(i) * (g)->ancho + (j))` en coordenadas con relleno: fila propia `k` ↔ `i = k + halo`, columna del mapa `c` ↔ `j = c + 1`.
  - `int grilla_crear(Grilla*, int filas, int cols, int halo)` (calloc, 0 ok / −1 error), `void grilla_liberar(Grilla*)`, `void grilla_intercambiar(Grilla*, Grilla*)` (swap de structs), `void grilla_copiar(Grilla *dst, const Grilla *src)` (mismas dimensiones). Se elimina `grilla_celda`.
  - En `tests/test_modelo.c`: macro `CHECK(cond)` que imprime archivo:línea y devuelve 0 si falla.
- Makefile: `CC = gcc`; `CFLAGS ?= -std=c11 -O2 -Wall -Wextra` y `CFLAGS += -fopenmp` aparte; `BSP_DIR ?= $(HOME)/opt/bsponmpi`, `BSP_INC = -I$(BSP_DIR)/include`, `BSP_LIB = -L$(BSP_DIR)/lib -lbsponmpi` (ajustar en tarea 8 al nombre real); objetivo `asan` que compila tests con `-fsanitize=address,undefined -g`.

- [ ] **Step 1:** Escribir tests `params_por_defecto_validos` (`params_validar(&PARAMS_POR_DEFECTO)==0`), `params_invalidos` (φ=0.8, ρ=0.3 → ≠0; γ1=1.5 → ≠0; N=10 con b=1,C=100 → ≠0) y `grilla_crear_ceros` (5×7 halo 2: `ancho==9`, todo en 0, `IDX(&g,2,1)` es la celda (0,0)).
- [ ] **Step 2:** `make test` → falla (compila pero `PENDIENTE` termina el programa).
- [ ] **Step 3:** Implementar params, grilla y cambios del Makefile.
- [ ] **Step 4:** `make clean && make && make test` → 0 advertencias, los 3 tests OK, el resto SKIP.
- [ ] **Step 5:** Commit `feat: parámetros, grilla con halo parametrizado y Makefile corregido`.

### Task 2: Vecindad hexagonal

**Files:** Modify `include/hexgrid.h`, `src/hexgrid.c`, `tests/test_modelo.c`

**Interfaces:**
- Produces:
  - Convención: columnas impares **del mapa** (`c = j − 1`) desplazadas media celda hacia abajo.
  - `extern const int VECINOS_PAR[6][2]  = {{-1,0},{+1,0},{-1,-1},{0,-1},{-1,+1},{0,+1}};`
  - `extern const int VECINOS_IMPAR[6][2] = {{-1,0},{+1,0},{0,-1},{+1,-1},{0,+1},{+1,+1}};`
  - `static inline const int (*vecinos_de(int j))[2]` en el header: tabla según paridad de `j − 1`.
  - `double suma_vecinos(const double *v, int ancho, int i, int j)`: suma en el orden de la tabla.
- [ ] **Step 1:** Tests `paridad_hex` (en una grilla 6×6 halo 1: vecinos de la celda de mapa (2,2) son {(1,2),(3,2),(1,1),(2,1),(1,3),(2,3)} y de (2,3) son {(1,3),(3,3),(2,2),(3,2),(2,4),(3,4)}) y `vecindad_simetrica` (para toda celda interior A y cada vecino B, A está en los vecinos de B).
- [ ] **Step 2:** `make test` → FALLA/termina.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test` → OK.
- [ ] **Step 5:** Commit `feat: vecindad hexagonal con paridad de la columna del mapa`.

### Task 3: RNG por contador

**Files:** Modify `include/rng.h`, `src/rng.c`, `tests/test_modelo.c`

**Interfaces:**
- Produces: `double uniforme(uint64_t semilla, int anio, int64_t celda, int64_t flujo)` en [0,1); `celda = fila_global * cols + col`. Constantes en `rng.h`: `#define FLUJO_INCLUSION(p) ((int64_t)(p)->M * (p)->N)`, `#define FLUJO_SUPERVIVENCIA(p) (FLUJO_INCLUSION(p) + 1)`, `#define ANIO_INICIAL (-1)`.
- Algoritmo (no lo determina la firma):
```c
static inline uint64_t mix(uint64_t z) {           /* finalizador SplitMix64 */
    z += 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
/* h = mix(mix(mix(mix(semilla) ^ (uint64_t)(anio+1)) ^ (uint64_t)celda) ^ (uint64_t)flujo);
   return (h >> 11) * 0x1.0p-53; */
```
- [ ] **Step 1:** Test `rng_reproducible`: mismos argumentos → mismo valor; 10⁶ valores en [0,1) con media en 0.5 ± 0.002; cambiar cualquiera de los 4 argumentos en 1 cambia el valor.
- [ ] **Step 2:** `make test` → termina en PENDIENTE.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test` → OK.
- [ ] **Step 5:** Commit `feat: RNG por contador (SplitMix64)`.

### Task 4: Regla 1 — microescala

**Files:** Modify `include/reglas.h`, `src/reglas.c`, `tests/test_modelo.c`

**Interfaces:**
- Consumes: `Grilla`, `IDX`, `uniforme`.
- Produces: `void microescala(Grilla *P, const Params *p, int anio, int fila_global0, int i0, int i1);` — recorre filas con relleno `[i0, i1)`, columnas `1..cols`. La fila global de la fila con relleno `i` es `fila_global0 + (i − P->halo)`; las celdas con fila global fuera de `[0, p->filas)` se saltan. `n0 = lround(π·C)`; si `n0 == 0` se salta; por réplica `r`, paso `k`: `u = uniforme(semilla, anio, celda, r*N + k)`, nace si `u < b·n(1−n/C)/N`, muere si `u < b·n(1−n/C)/N + d·n/N`; `π = (Σ_r n_r) / (M·C)`. `#pragma omp parallel for schedule(runtime)` sobre filas; antes de la región, `omp_set_schedule(p->schedule_dinamico ? omp_sched_dynamic : omp_sched_static, 0)`.
- [ ] **Step 1:** Tests `grilla_vacia` (grilla 10×10 en 0, 5 años de microescala → todo 0) y `equilibrio_logistico` (una celda con π=0.1, 30 años de microescala sola → π ∈ [0.75, 0.85]).
- [ ] **Step 2:** `make test` → termina en PENDIENTE.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test` → OK.
- [ ] **Step 5:** Commit `feat: regla 1 (microescala) con OpenMP`.

### Task 5: Inclusión, regla 2 (emisión) y regla 3 (actualización)

**Files:** Modify `include/reglas.h`, `src/reglas.c`, `tests/test_modelo.c`

**Interfaces:**
- Produces:
  - `void inclusion(const Grilla *P, Grilla *I, const Params *p, int anio, int fila_global0, int i0, int i1);` — escribe `I` = 1.0 o 0.0. Celdas fuera del mapa (columna de relleno o fila global fuera de rango): **siempre 1** (celdas auxiliares absorbentes; decisión mía). Si `!p->inclusion`, todo 1. Si no: `w` = nº de vecinas con `P>0` (+1 si `P(x)>0`), `dmax = max_k |P(x) − P(k)|`, `p_I = w/(1.0+w)·dmax`, `I = uniforme(semilla, anio, celda, FLUJO_INCLUSION(p)) < p_I`.
  - `void emision(const Grilla *P, const Grilla *I, Grilla *E, Grilla *S, const Params *p, int fila_global0, int i0, int i1);` — fuera del mapa o `I(x)=0`: `E=S=0`. Si no: `m` = nº de incluidas en `V(x)` (contando `x`), `π̄` = media de `P` sobre esas; si `P(x) > 0` y `P(x) ≥ π̄`: `E = γ1·(P−π̄)`, `S = γ2·E/m`; si no, 0.
  - `void actualizacion(const Grilla *P, const Grilla *I, const Grilla *E, const Grilla *S, Grilla *Pn, const Params *p, int anio, int fila_global0);` — sobre filas propias. `llegada = I(x) ? S(x) + suma_vecinos(S) : 0`. Contribuyente (`E>0`): `Pn = P − E + llegada`. No contribuyente con `llegada > 0`: si `supervivencia_paper || P == 0`, sorteo `uniforme(…, FLUJO_SUPERVIVENCIA(p)) < φ + ρ·(4/M_PI)·atan(P+llegada)` → `Pn = P + llegada`, si falla `Pn = 0`; si no hay sorteo, `Pn = P + llegada`. Resto: `Pn = P`. Al final `Pn = fmin(Pn, 1.0)`.
  - Las tres usan `#pragma omp parallel for schedule(static)`.
- [ ] **Step 1:** Tests:
  - `conservacion`: grilla 20×20, foco π=0.5 en (10,10), `inclusion=0, γ2=1, φ=1, ρ=0`; una emisión + actualización → `Σ Pn == Σ P` con tolerancia 1e-12.
  - `emision_foco`: celda aislada π=0.7, inclusión apagada → `E = 0.8·(0.7 − 0.1) = 0.48`, `S = 0.8·0.48/7`.
  - `densidades_en_rango`: 20 años completos (micro → inclusión → emisión → actualización → swap) desde bosque al azar → todo en [0,1].
  - `inclusion_aislada`: celda aislada π=0.6 → `p_I = 0.5·0.6 = 0.3`; con 10⁴ semillas, frecuencia de `I=1` en 0.30 ± 0.02.
- [ ] **Step 2:** `make test` → termina en PENDIENTE.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test` → OK.
- [ ] **Step 5:** Commit `feat: inclusión, emisión y actualización (reglas 2 y 3)`.

### Task 6: Bucle secuencial/OpenMP, condiciones iniciales y estadísticas

**Files:** Modify `include/simulacion.h`, `src/simulacion.c`, `include/inicial.h`, `src/inicial.c`, `tests/test_modelo.c`

**Interfaces:**
- Produces:
  - `int halo_necesario(const Params *p, char diseno);` → `'S'` y `'A'`: `1 + inc`; `'B'`: `2 + inc`.
  - `void estadisticas_filas(const Grilla *P, double *pob_fila, int *inf_fila);` — por fila propia, suma en orden de columnas.
  - `int simular(const Params *p, Grilla *P, Resultado *r);` — `P` creada con `halo_necesario(p,'S')`. Grillas `I, E, S, Pn` del mismo tamaño. Por año: `microescala(…, P->halo, P->halo+filas)`, `inclusion` y `emision` sobre filas `[halo−1, halo+filas+1)` acotado al arreglo, `actualizacion`, swap. `Resultado` con `poblacion[anios+1]` e `infestadas[anios+1]` (año 0 = inicial), sumadas en serie sobre `estadisticas_filas`. Tiempos con `omp_get_wtime()`.
  - `int inicial_aplicar(Grilla *G, const Params *p, const char *tipo, int fila_global0);` — reemplaza las 4 funciones de `inicial.h`. `tipo`: `"centro"` (celda (filas/2, cols/2) = 1), `"aleatorio"` (k=5 focos π=1 en celdas `uniforme(semilla, ANIO_INICIAL, f, 0)`), `"uniforme"` (π = 0.2 + 0.6·`uniforme(semilla, ANIO_INICIAL, celda, 0)`), si no: ruta CSV (todas las filas globales; se copian sólo las propias). Devuelve 0 o −1 con mensaje.
- [ ] **Step 1:** Tests:
  - `openmp_igual_secuencial`: 40×40, 10 años, `"uniforme"`; con `omp_set_num_threads(1)` y con 4 → `memcmp` de la grilla final == 0 y series idénticas. Repetir con `schedule_dinamico=1`.
  - `mas_hebras_que_filas`: 3×50, 8 hebras contra 1 → idéntico.
  - `grillas_degeneradas`: 1×1, 1×7, 7×1 con `"centro"`, 5 años → retorna 0.
  - `foco_se_expande`: 30×30 `"centro"`, 15 años → `infestadas[15] > 1`.
- [ ] **Step 2:** `make test` → termina en PENDIENTE.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test` → OK; `make asan && ./build/test_modelo_asan` → OK sin reportes.
- [ ] **Step 5:** Commit `feat: bucle de simulación, condiciones iniciales y estadísticas deterministas`.

### Task 7: Salidas y ejecutable `simular`

**Files:** Modify `include/io.h`, `src/io.c`, `apps/simular.c`, `Makefile` (quitar `-Wno-unused-parameter`); Create `tests/test_cli.sh`

**Interfaces:**
- Produces:
  - `int guardar_csv(const Grilla *G, const char *ruta)`: `filas` líneas, `cols` valores `%.17g` separados por coma.
  - `int guardar_series(const Resultado *r, int anios, const char *ruta)`: cabecera `anio,poblacion,infestadas`.
  - `int guardar_resumen(const Params *p, const Resultado *r, int hebras, int procesadores, char diseno, const char *ruta)`: JSON con todos los `Params`, `hebras`, `procesadores`, `diseno`, `t_microescala`, `t_emision`, `t_actualizacion`, `t_total`.
  - CLI: `--filas --cols --anios --semilla --gamma1 --gamma2 --inicial --salida --sin-inclusion --supervivencia paper|nuevas --schedule static|dynamic`. Crea la carpeta de salida (`mkdir -p` vía `mkdir()` recursivo). Escribe `final.csv`, `series.csv`, `resumen.json`. Imprime una línea `t_total=<s>`.
- [ ] **Step 1:** `tests/test_cli.sh` (bash, `set -e`): corre `./build/simular --filas 30 --cols 30 --anios 5 --inicial centro --salida $TMP` y verifica los 3 archivos y 30 líneas en `final.csv`; con un CSV de 3×4 y `--filas 30` → código ≠ 0; con un valor 1.5 en el CSV → código ≠ 0. Objetivo `make test` corre también este script.
- [ ] **Step 2:** `make test` → falla.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make clean && make && make test` → 0 advertencias, todo OK.
- [ ] **Step 5:** Medir `time ./build/simular --filas 512 --cols 512 --anios 10 --inicial uniforme` con 1 hebra; ajustar tamaño base para que quede entre 5 y 30 s y anotarlo en `docs/paralelizacion.md` (sección Experimentos).
- [ ] **Step 6:** Commit `feat: ejecutable simular con salidas CSV/JSON`.

## Fase 2 — BSP

### Task 8: Instalar BSPonMPI y compilar `make bsp`

**Precondición:** el usuario corrió `sudo apt install -y openmpi-bin libopenmpi-dev` (`which mpicc` responde).

**Files:** Modify `Makefile`, `README.md` (sección Instalación); Create `scripts/instalar_bsponmpi.sh`

- [ ] **Step 1:** `scripts/instalar_bsponmpi.sh`: clona `https://github.com/wijnand-suijlen/bsponmpi` en `~/src/bsponmpi`, compila con su sistema (CMake) e instala en `~/opt/bsponmpi`. Si falla con GCC 15, reintentar con `CFLAGS=-std=gnu99` / `CMAKE_C_STANDARD=99`; anotar cada parche en el script. Si 1.x no compila, usar 0.x de SourceForge y avisar al usuario antes de seguir.
- [ ] **Step 2:** Ajustar `BSP_INC`/`BSP_LIB` al nombre real de la biblioteca instalada.
- [ ] **Step 3:** Programa mínimo `tests/hola_bsp.c` (cada proceso imprime `bsp_pid()/bsp_nprocs()`); objetivo `make hola-bsp`; `mpirun -np 4 ./build/hola_bsp` → 4 líneas distintas.
- [ ] **Step 4:** Commit `build: instalación de BSPonMPI y objetivo make bsp`.

### Task 9: Reparto, halos BSMP y diseño A

**Files:** Modify `include/bsp_sim.h`, `src/bsp_sim.c`; Create `tests/test_bsp.c`; Modify `Makefile` (objetivo `test-bsp`)

**Interfaces:**
- Consumes: todo lo de la fase 1.
- Produces:
  - `void reparto_filas(int filas, int nprocs, int pid, int *inicio, int *fin);` — bloques: los primeros `filas % nprocs` reciben una fila más.
  - `void enviar_halos(const Grilla *A, int nfilas, int id);` — `bsp_send` de las `nfilas` primeras filas propias a `pid−1` (tag `{id, 1}` = "viene de abajo") y las `nfilas` últimas a `pid+1` (tag `{id, 0}`), cada una como `nfilas·ancho` doubles. Tag de 2 ints; `bsp_set_tagsize` una vez al inicio.
  - `void leer_halos(Grilla *const *grillas, int ngrillas, int nfilas);` — tras `bsp_sync`, recorre `bsp_qsize` mensajes, con `bsp_get_tag` decide grilla y lado, `bsp_move` al halo. Halos sin vecino (mapa) quedan en 0.
  - `typedef struct { double w, espera, t_total; long h; } MetricasBSP;` (acumuladas por procesador).
  - `int simular_bsp(const Params *p, char diseno, const char *inicial, Grilla *final0, Resultado *r0, MetricasBSP *m_todos);` — `final0`, `r0`, `m_todos` (arreglo de `nprocs`) sólo se llenan en pid 0 (puede pasarse NULL en los demás). Grilla local con `halo_necesario(p, diseno)`.
  - Diseño A, por año: (1) `microescala` en filas propias; `enviar_halos(P, 1+inc, 0)`; `bsp_sync`; `leer_halos`. (2) `inclusion` en `[halo−1, halo+filas+1)` (local: usa el halo de `P`, no se comunica `I`); `emision` en filas propias; `enviar_halos(S, 1, 1)` (la actualización sólo necesita `S` de las vecinas; `E` e `I` son propios); `bsp_sync`; `leer_halos`. (3) `actualizacion`; swap.
  - Al final: cada proc manda a pid 0 sus filas finales (tag = fila global) y sus `pob_fila`/`inf_fila` de cada año; pid 0 suma en serie en orden global de filas → mismas series que `simular`. Tiempos con `bsp_time()`; `espera` = tiempo dentro de `bsp_sync`; `h` = doubles enviados.
- [ ] **Step 1:** `tests/test_bsp.c` (ejecutable BSP; pid 0 corre además `simular` y compara con `memcmp`): `reparto_cubre` (para filas ∈ {1,7,50,512}, nprocs ∈ {1,2,3,4}: sin huecos ni solapes, diferencia ≤ 1), `bsp_A_igual_secuencial` (50×40, 10 años, `"uniforme"`, inc=1) y `bsp_A_sin_inclusion`. Objetivo `make test-bsp` = `mpirun -np 2` y `-np 3`.
- [ ] **Step 2:** `make test-bsp` → falla.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test-bsp` → OK con 2 y 3 procesadores; también con `OMP_NUM_THREADS=2 mpirun --bind-to none -np 2`.
- [ ] **Step 5:** Activar en `tests/test_modelo.c` la entrada `reparto_filas` como "ver test_bsp" y commit `feat: BSP diseño A con halos BSMP`.

### Task 10: Diseño B

**Files:** Modify `src/bsp_sim.c`, `tests/test_bsp.c`

**Interfaces:**
- Diseño B, por año: `enviar_halos(P, 2+inc, 0)`; `bsp_sync`; `leer_halos`; `microescala` en filas `[0, filas+2·halo)` (todas, incluido halo); `inclusion` en `[1, filas+2·halo−1)`; `emision` en `[halo−1, halo+filas+1)`; `actualizacion`; swap. Si algún procesador tiene `filas < halo`, pid 0 imprime `"diseño B: cada procesador necesita al menos %d filas"` y todos devuelven −1 (decisión tomada antes del primer superpaso, sin comunicación: todos conocen el reparto).
- [ ] **Step 1:** Tests `bsp_B_igual_secuencial` (inc=1 e inc=0) y `bsp_B_pocas_filas` (5 filas, p=3, inc=1 → devuelve −1 en todos).
- [ ] **Step 2:** `make test-bsp` → falla.
- [ ] **Step 3:** Implementar.
- [ ] **Step 4:** `make test-bsp` → OK.
- [ ] **Step 5:** Commit `feat: BSP diseño B (un superpaso por año)`.

### Task 11: Ejecutable `simular_bsp` y medición de G y L

**Files:** Modify `apps/simular_bsp.c`; Create `apps/medir_gl.c`; Modify `Makefile`

**Interfaces:**
- `simular_bsp`: mismas opciones que `simular` + `--diseno A|B`. pid 0 escribe `final.csv`, `series.csv`, `resumen.json` (con `procesadores`, `diseno`, y arreglo `metricas` con `w`, `espera`, `h`, `t_total` por procesador).
- `medir_gl`: para h = 0, 64, 128, …, 8192 doubles (cada proc manda h/(p−1) a cada otro con `bsp_put`), 200 repeticiones de superpaso, mediana por h; ajuste lineal `T(h) = G·h + L`; imprime `G` y `L` en segundos y en flops (calibrando `r` con un bucle DAXPY) y escribe `resultados/gl_p<p>.csv`.
- [ ] **Step 1:** Verificar: `mpirun -np 3 ./build/simular_bsp --filas 50 --cols 40 --anios 10 --inicial uniforme --diseno A --salida /tmp/x` y `./build/simular` con los mismos argumentos → `cmp` de `final.csv` y `series.csv` sin diferencias. Lo mismo con B.
- [ ] **Step 2:** Implementar ambos.
- [ ] **Step 3:** Correr la verificación del paso 1 → sin diferencias; `mpirun -np 4 ./build/medir_gl` → G > 0, L > 0, ajuste con R² ≥ 0.9.
- [ ] **Step 4:** Commit `feat: ejecutable simular_bsp y medición de G y L`.

## Fase 3 — Mediciones y gráficos

### Task 12: `benchmark.py` y corrida de experimentos

**Files:** Modify `scripts/benchmark.py`; Create `scripts/experimentos.sh`

**Interfaces:**
- `benchmark.py --modo hebras|bsp|hibrido|ab|desbalance` + opciones del docstring; escribe CSV `modo,procesadores,hebras,diseno,inicial,schedule,inclusion,tiempo_s,speedup,eficiencia,w_max,w_min,espera_max` en `resultados/benchmark/<modo>.csv`. Lanza OpenMP con `OMP_NUM_THREADS=n OMP_PROC_BIND=close OMP_PLACES=cores`; BSP con `mpirun --bind-to none -x OMP_NUM_THREADS -np p`. Mediana de `--repeticiones` (5). T1 = secuencial con 1 hebra.
- `experimentos.sh`: corre los 7 experimentos del spec en orden (hebras 1,2,4,8; bsp 1,2,4; híbrido 4×1, 2×2, 1×4; G y L p=2,4; A vs B con y sin inclusión p=2,4; desbalance uniforme vs centro, static vs dynamic, p=4), registrando `lscpu` y fecha en `resultados/benchmark/maquina.txt`.
- [ ] **Step 1:** `python3 scripts/benchmark.py --modo hebras --max 2 --filas 64 --cols 64 --anios 2 --repeticiones 2` → CSV con 2 filas y speedup en la fila de 1 hebra = 1.0.
- [ ] **Step 2:** Implementar.
- [ ] **Step 3:** Correr el paso 1 → OK. Luego `bash scripts/experimentos.sh` (en segundo plano; con el equipo enchufado y sin otras cargas).
- [ ] **Step 4:** Commit de scripts y de `resultados/benchmark/*.csv` (forzar con `git add -f`, son datos del informe).

### Task 13: `graficar.py` y figuras

**Files:** Modify `scripts/graficar.py`; Create `informe/figuras/` (generadas)

**Interfaces:** tipos `mapa`, `series`, `escala`, `ab`, `desbalance`, `gl`; cada uno escribe PDF (para LaTeX) y PNG (para la presentación) en `--salida`. `mapa`: hexágonos flat-top con columnas impares bajadas media celda (misma convención de la tarea 2), escala de color de 0 a 1. `escala`: speedup con recta ideal y eficiencia, línea vertical en 4 núcleos físicos.
- [ ] **Step 1:** Generar un mapa de 30×30 tras 15 años desde `"centro"` y revisar visualmente que la mancha sea aproximadamente circular (comprueba la paridad).
- [ ] **Step 2:** Implementar todos los tipos y generar las figuras de los CSV de la tarea 12 en `informe/figuras/`.
- [ ] **Step 3:** Commit `feat: gráficos de resultados`.

## Fase 4 — Documentación, informe y presentación

### Task 14: Documentación del repo

**Files:** Modify `README.md`, `docs/modelo.md`, `docs/paralelizacion.md`, `include/*.h` (comentarios)
- [ ] **Step 1:** `modelo.md`: decisiones pendientes → "Decisiones tomadas" (las 6 del spec, con la fórmula corregida de `p_S` y la regla de celdas auxiliares). `paralelizacion.md`: `C`→`n` en costos, halos con inclusión, fórmulas `T_A`/`T_B` del spec, *binding* de `mpirun`, descarte del reparto cíclico. README: estado, plan de trabajo marcado, cómo reproducir (`make`, `make test`, `make bsp`, `make test-bsp`, `scripts/experimentos.sh`).
- [ ] **Step 2:** `grep -n "TODO\|PENDIENTE" src apps include` → vacío (salvo `pendiente.h`).
- [ ] **Step 3:** Commit `docs: decisiones del modelo y guía de reproducción`.

### Task 15: Informe (LaTeX, plantilla USACH/DIINF)

**Files:** Create `informe/informe.tex`, `informe/referencias.bib`, `informe/Makefile`
- Portada estilo USACH/DIINF con `docs/img/logo-usach-fing.png` y `logo-usach-diinf.png`: Universidad de Santiago de Chile, Facultad de Ingeniería, Departamento de Ingeniería Informática, curso, título, integrantes, profesor, fecha. Si el equipo tiene la plantilla oficial `.tex`, se reemplaza el preámbulo.
- Secciones: Introducción; Modelo (reglas, decisiones y diferencias con el paper); Diseño paralelo (stencil, doble buffer, gather, RNG por contador, BSP A/B con costos, OpenMP, híbrido); Metodología experimental (máquina, tamaños, repeticiones, binding, advertencia de G y L locales); Resultados (las figuras de la tarea 13 + tabla G/L + predicción del modelo BSP vs medido); Discusión (desbalance, HT, límites); Conclusiones; Referencias.
- [ ] **Step 1:** `cd informe && latexmk -pdf informe.tex` → PDF sin errores ni referencias indefinidas (`grep -c "undefined" informe.log` = 0).
- [ ] **Step 2:** Commit `docs: informe`.

### Task 16: Presentación (~15 min)

**Files:** Modify `docs/presentacion/index.html`
- Agregar 5–7 diapositivas tras las existentes (total 15–18 para ~15 min): implementación (estructura, RNG, halos), A vs B, escalamiento OpenMP/BSP/híbrido, desbalance, G y L, conclusiones. Imágenes PNG de `informe/figuras/` incrustadas en base64, como las actuales. Mantener el estilo y la navegación con flechas.
- [ ] **Step 1:** Abrir en el navegador (o `python3 -m http.server`) y recorrer todas las diapositivas: sin imágenes rotas, sin desbordes; contar diapositivas (15–18).
- [ ] **Step 2:** Commit `docs: diapositivas de resultados`.

### Task 17: Verificación final

- [ ] **Step 1:** `make clean && make && make test && make bsp && make test-bsp` → 0 advertencias, todo OK.
- [ ] **Step 2:** Revisar que cada número citado en informe y presentación salga de `resultados/benchmark/*.csv`.
- [ ] **Step 3:** Resumen al usuario de lo hecho y de los commits pendientes de `push`.
