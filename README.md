![Mountain pine beetle — cellular automata HPC](docs/img/portada.png)

# Mountain Pine Beetle Cellular Automata HPC 🪲🌲

Proyecto del curso de Computación Paralela (USACH). Simulación de la expansión del **escarabajo del pino de montaña** (*Dendroctonus ponderosae*) con un autómata celular estocástico multiescala, con una paralelización híbrida **BSP + OpenMP**: superpasos BSP entre procesadores (memoria distribuida, con halos) y hebras OpenMP dentro de cada uno (memoria compartida).

Modelo base: [Liu & Estep (2025), *Royal Society Open Science*](https://doi.org/10.1098/rsos.241934) ([PDF en el repo](docs/papers/Liu_Estep_2025_RSOS.pdf), licencia CC BY 4.0).

> **Estado:** implementado y medido. Las versiones secuencial, OpenMP y BSP (diseños A y B) dan resultados idénticos bit a bit; ver `make test` y `make test-bsp`.

## Idea

- Cada **celda** de una grilla hexagonal es un trozo de bosque (uno o muchos árboles) y guarda la **densidad de escarabajos** (entre 0 y 1).
- Cada **año**:
  1. **Microescala:** la población nace y muere dentro de cada celda (proceso estocástico).
  2. **Inclusión:** se sortea qué celdas participan en la dispersión.
  3. **Emisión:** las celdas con más escarabajos que su vecindad dispersan una parte.
  4. **Actualización:** lo dispersado llega a los vecinos; parte muere en el viaje y las celdas que reciben sobreviven con cierta probabilidad.
- Cada celda sólo depende de sus vecinas, así que el problema es un *stencil* paralelizable.

Detalles: [`docs/modelo.md`](docs/modelo.md) y [`docs/paralelizacion.md`](docs/paralelizacion.md).

**Presentaciones.** HTML autocontenido (las imágenes van embebidas): descárgalas y ábrelas en el navegador, se navega con las flechas del teclado.

| Archivo | Cuándo | Qué es |
|---|---|---|
| [`primera-presentacion.html`](docs/presentacion/primera-presentacion.html) | 30 nov 2026 | La idea: el sistema, las tres reglas y la paralelización híbrida. 17 diapositivas. |
| [`borrador-diciembre.html`](docs/presentacion/borrador-diciembre.html) | dic 2026 | La anterior más las diapositivas de resultados, antes de reestructurarlas. 22 diapositivas; no se presentó. |
| [`segunda-presentacion.html`](docs/presentacion/segunda-presentacion.html) | 22 dic 2026 | La defensa del proyecto: código y resultados. 23 diapositivas; también en [PDF](docs/presentacion/segunda-presentacion.pdf). Las [notas](docs/presentacion/notas-segunda-presentacion.md) ([PDF](docs/presentacion/notas-segunda-presentacion.pdf)) explican cada diapositiva con más detalle. |
| [`bosque-3d.html`](docs/presentacion/bosque-3d.html) | 23 dic 2026 | La plaga como un bosque en 3D, con los datos de una corrida de 200 años (4 procesos × 2 hebras). Se gira con el mouse; cómo se hace: [`docs/vista-en-vivo.md`](docs/vista-en-vivo.md). |

## Estructura

```
include/            cabeceras: firma y documentación de cada parte
  params.h          parámetros del modelo (Tabla 2 del paper) y validación
  grilla.h          grilla con relleno (frontera absorbente y halos de ancho variable)
  hexgrid.h         vecindad hexagonal (paridad de la columna del mapa)
  rng.h             números aleatorios por contador (SplitMix64, reproducibles en paralelo)
  reglas.h          microescala, inclusión, emisión y actualización (con OpenMP)
  simulacion.h      bucle en un procesador (secuencial u OpenMP) y estadísticas
  bsp_sim.h         bucle BSP: reparto por filas, halos BSMP, diseños A y B
  inicial.h         condiciones iniciales (centro, aleatorio, uniforme, mancha, CSV)
  io.h, cli.h       salida CSV/JSON y opciones de línea de comandos
src/                implementación de cada cabecera
apps/
  simular.c         ejecutable secuencial / OpenMP
  simular_bsp.c     ejecutable BSP + OpenMP (BSPlib)
  medir_gl.c        medición de G y L de la máquina
tests/              test_modelo.c (modelo y OpenMP), test_cli.sh, test_bsp.c (BSP), test_evolucion.sh, hola_bsp.c
scripts/            instalar_bsponmpi.sh, benchmark.py, experimentos.sh, graficar.py;
                    vivo.sh (la plaga en la terminal) y bosque3d.sh (además, en 3D en el navegador)
datos/              mapas de entrada (.csv)
resultados/         salidas (se versionan benchmark_i9, que usan el informe y la presentación, y benchmark, la campaña anterior en un i7)
informe/            informe en LaTeX (plantilla USACH/DIINF) y figuras
docs/               modelo, paralelización, referencias, imágenes, presentación
  recorrido/        explicación del código pieza por pieza (alto nivel y línea por línea)
Makefile
```

## Instalación

**Lenguaje: C** (confirmado con el profesor): OpenMP (`#pragma omp parallel for`) más BSPlib (BSPonMPI).

**Todo se ejecuta localmente**, en una sola máquina multinúcleo: no hay clúster. Se necesita:

- **GCC** (trae OpenMP: `-fopenmp`) y **OpenMPI**: `sudo apt install build-essential openmpi-bin libopenmpi-dev`.
- **BSPonMPI** (versión 1.x de W. Suijlen), una implementación de BSPlib sobre MPI. `scripts/instalar_bsponmpi.sh` la compila e instala en `~/opt/bsponmpi` sin sudo (incluye los parches para CMake 4 y GCC 15). Si queda en otro lugar: `make bsp BSP_DIR=/ruta`. Prueba: `make hola-bsp && mpirun -np 4 ./build/hola_bsp`.
- En Windows, lo más simple es usar **WSL** (Ubuntu) y hacer todo ahí.
- Scripts de apoyo: el instalador crea `.venv` con numpy, matplotlib y cmake (`pip install -r requirements.txt`).

## Uso

```bash
make                 # simulador secuencial/OpenMP y tests
make test            # tests del modelo, OpenMP y línea de comandos
make bsp             # simulador BSP + OpenMP y medir_gl (requiere BSPonMPI)
make test-bsp        # BSP con 1, 2 y 3 procesadores y en modo híbrido, comparado con el secuencial
make asan            # tests con AddressSanitizer

./build/simular --help
OMP_NUM_THREADS=4 ./build/simular --filas 256 --cols 256 --anios 10 --inicial uniforme
mpirun --bind-to none -np 4 ./build/simular_bsp --filas 256 --cols 256 --diseno A
OMP_NUM_THREADS=2 mpirun --bind-to none -x OMP_NUM_THREADS -np 2 ./build/simular_bsp --diseno B   # híbrido 2 × 2

bash scripts/vivo.sh 4 2                                         # la plaga en vivo en la terminal (docs/vista-en-vivo.md)
bash scripts/bosque3d.sh 4 2                                     # y al terminar, la misma corrida en 3D en el navegador

bash scripts/experimentos.sh                                     # todas las mediciones en la máquina propia (~35 min)
```

Regenerar figuras, tablas e informe (sin la máquina en uso durante las mediciones):

```bash
OMP_NUM_THREADS=4 ./build/simular --filas 60 --cols 60 --anios 60 --inicial centro --salida resultados/mapa60
python scripts/consolidar_i9.py                   # ordena resultados/benchmark_i9 para el informe
B=resultados/benchmark_i9/informe
for T in claro oscuro; do G=".venv/bin/python scripts/graficar.py --tema $T --salida informe/figuras"
  $G escala $B/hebras.csv $B/bsp.csv $B/hibrido.csv; $G ab $B/ab.csv; $G desbalance $B/desbalance.csv
  $G gl $B/gl_p2.json $B/gl_p4.json $B/gl_p8.json; $G mapa resultados/mapa60/final.csv; $G series resultados/mapa60/series.csv
done
.venv/bin/python scripts/tablas_informe.py        # informe/resultados.tex (mapa 60×60, 60 años por defecto)
cd informe && latexmk -pdf informe.tex
```

Calibración (problema inverso estocástico; datos, pilotos, corrida principal, escalamiento; ~35 min):

```bash
bash scripts/calibracion.sh
```

Cada corrida escribe `final.csv`, `series.csv` y `resumen.json` en `--salida` (por defecto `resultados/`). Con `--evolucion` escribe además `evolucion.csv`, el mapa de cada año.

## Plan de trabajo

**Modelo (en C)**
- [x] `params` y `grilla`: validación, reserva de memoria, acceso a celdas
- [x] `hexgrid`: vecinos y suma de la vecindad
- [x] `rng`: RNG por contador
- [x] `reglas`: microescala, inclusión, emisión y actualización
- [x] `simulacion`: versión secuencial de referencia
- [x] `inicial` e `io`: condiciones iniciales y salida CSV/JSON
- [x] Decisiones del modelo (ver `docs/modelo.md`)

**Paralelización**
- [x] Lenguaje confirmado con el profesor: C + OpenMP + BSPlib
- [x] OpenMP: cómputo local con hebras (`#pragma omp parallel for`)
- [x] BSP: reparto de filas, halos y superpasos (diseño A)
- [x] Diseño B: halo ancho, 1 superpaso por año
- [x] Versión híbrida BSP + OpenMP

**Experimentos**
- [x] Tests de consistencia: OpenMP y BSP iguales al secuencial
- [x] Medir G y L en la máquina local
- [x] Escalamiento fuerte local y comparación de los diseños A y B
- [x] Análisis de desbalance de carga
- [x] Calibración contra el patrón real (figura 26 del paper, digitalizada) con el problema inverso estocástico de los autores

**Entrega**
- [x] Visualizaciones con `scripts/graficar.py`
- [x] Informe (`informe/`) y presentación (`docs/presentacion/`)

## Equipo

Cristopher Angulo · Estrella Parraguez · Pablo Figueroa

## Referencias

Ver [`docs/referencias.md`](docs/referencias.md).
