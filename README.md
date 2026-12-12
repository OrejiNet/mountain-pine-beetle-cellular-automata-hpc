![Mountain pine beetle — cellular automata HPC](docs/img/portada.png)

# Mountain Pine Beetle Cellular Automata HPC 🪲🌲

Proyecto del curso de Computación Paralela (USACH). Simulación de la expansión del **escarabajo del pino de montaña** (*Dendroctonus ponderosae*) con un autómata celular estocástico multiescala, con una paralelización híbrida **BSP + OpenMP**: superpasos BSP entre procesadores (memoria distribuida, con halos) y hebras OpenMP dentro de cada uno (memoria compartida).

Modelo base: [Liu & Estep (2025), *Royal Society Open Science*](https://doi.org/10.1098/rsos.241934) ([PDF en el repo](docs/papers/Liu_Estep_2025_RSOS.pdf), licencia CC BY 4.0).

> **Estado:** esqueleto en C. Las funciones tienen firma, documentación y `TODO`, pero aún no están implementadas.

## Idea

- Cada **celda** de una grilla hexagonal es un trozo de bosque (uno o muchos árboles) y guarda la **densidad de escarabajos** (entre 0 y 1).
- Cada **año**:
  1. **Microescala:** la población nace y muere dentro de cada celda (proceso estocástico).
  2. **Emisión:** las celdas con más escarabajos que su vecindad dispersan una parte.
  3. **Actualización:** lo dispersado llega a los vecinos; parte muere en el viaje y las celdas vacías se colonizan con cierta probabilidad.
- Cada celda sólo depende de sus vecinas, así que el problema es un *stencil* paralelizable.

Detalles: [`docs/modelo.md`](docs/modelo.md) y [`docs/paralelizacion.md`](docs/paralelizacion.md).

**Presentación de las reglas y la paralelización híbrida:** [`docs/presentacion/index.html`](docs/presentacion/index.html). Descárgala y ábrela en el navegador; se navega con las flechas del teclado.

## Estructura

```
include/            cabeceras: firmas y documentación de cada parte
  params.h          parámetros del modelo (Tabla 2 del paper)
  grilla.h          grilla con relleno (frontera absorbente y halos)
  hexgrid.h         vecindad hexagonal
  rng.h             números aleatorios por contador (reproducibles en paralelo)
  reglas.h          reglas 1, 2 y 3 (con OpenMP)
  simulacion.h      bucle en un procesador (secuencial u OpenMP)
  bsp_sim.h         bucle BSP: reparto por filas, halos, diseños A y B
  inicial.h         condiciones iniciales
  io.h              salida en CSV y JSON
  pendiente.h       macro PENDIENTE() para lo que falta implementar
src/                implementación de cada cabecera (hoy: stubs con TODO)
apps/
  simular.c         ejecutable secuencial / OpenMP
  simular_bsp.c     ejecutable BSP + OpenMP (BSPlib)
tests/test_modelo.c tests planificados (aparecen como SKIP)
scripts/            Python sólo de apoyo: benchmark.py (lanza mediciones), graficar.py
datos/              mapas de entrada (.csv)
resultados/         salidas (no se versionan)
docs/               modelo, paralelización, referencias, imágenes
  papers/           paper base en PDF
  presentacion/     presentación HTML (reglas, demo en vivo, BSP + OpenMP)
Makefile
```

## Instalación

**Lenguaje: C** (confirmado con el profesor): OpenMP literal (`#pragma omp parallel for`) más BSPlib.

**Todo se ejecuta localmente**, en una sola máquina multinúcleo: no hay clúster. Se necesita:

- **GCC** (trae OpenMP: `-fopenmp`).
- **OpenMPI** (o MPICH): `sudo apt install build-essential openmpi-bin libopenmpi-dev`.
- **BSPonMPI** (versión 1.x de W. Suijlen), una implementación de BSPlib sobre MPI. `scripts/instalar_bsponmpi.sh` la compila e instala en `~/opt/bsponmpi` sin sudo (incluye los parches para CMake 4 y GCC 15). Si queda en otro lugar: `make bsp BSP_DIR=/ruta`. Prueba: `make hola-bsp && mpirun -np 4 ./build/hola_bsp`.
- En Windows, lo más simple es usar **WSL** (Ubuntu) y hacer todo ahí.
- Para los scripts de apoyo: `pip install -r requirements.txt` (numpy y matplotlib).

## Uso

```bash
make                 # simulador secuencial/OpenMP y tests
make test            # hoy: todos los tests aparecen como SKIP
make bsp             # simulador BSP + OpenMP (requiere BSPonMPI)

./build/simular --help
OMP_NUM_THREADS=4 ./build/simular --filas 800 --cols 800 --inicial uniforme
mpirun -np 4 ./build/simular_bsp --filas 800 --cols 800 --diseno A
OMP_NUM_THREADS=2 mpirun -np 4 ./build/simular_bsp --diseno B     # híbrido: 4 × 2 = 8 núcleos

python scripts/benchmark.py --modo bsp --max 8
python scripts/graficar.py series resultados/series.csv
```

> **Estado:** esqueleto. Compila sin advertencias, pero cada función termina en `PENDIENTE("...")`, que avisa qué falta implementar y dónde. Al implementar una función, borren su `PENDIENTE` y activen su test en `tests/test_modelo.c`.

## Plan de trabajo

**Modelo (en C)**
- [ ] `params` y `grilla`: validación, reserva de memoria, acceso a celdas
- [ ] `hexgrid`: vecinos y suma de la vecindad
- [ ] `rng`: RNG por contador
- [ ] `reglas`: regla 1 (microescala), regla 2 (emisión), regla 3 (actualización)
- [ ] `simulacion`: versión secuencial de referencia
- [ ] `inicial` e `io`: condiciones iniciales y salida CSV/JSON
- [ ] Resolver las decisiones pendientes de `docs/modelo.md`

**Paralelización**
- [x] Lenguaje confirmado con el profesor: C + OpenMP + BSPlib
- [x] Esqueleto en C (cabeceras, stubs, Makefile, tests planificados)
- [ ] OpenMP: cómputo local con hebras (`#pragma omp parallel for`)
- [ ] BSP: primitivas, reparto de filas, halos y superpasos (diseño A)
- [ ] Diseño B: halo de 2 filas, 1 superpaso por año
- [ ] Versión híbrida BSP + OpenMP

**Experimentos**
- [ ] Tests de consistencia: OpenMP y BSP iguales al secuencial
- [ ] Medir G y L en la máquina local
- [ ] Escalamiento fuerte local, hasta los núcleos físicos, y comparación de los diseños A y B
- [ ] Análisis de desbalance de carga
- [ ] Calibración con la imagen aérea real (ScienceBase)

**Entrega**
- [ ] Visualizaciones con `scripts/graficar.py` (mapa, series, curvas de speedup)
- [ ] Informe

## Equipo

Cristopher Angulo · Estrella Parraguez · Pablo Figueroa

## Referencias

Ver [`docs/referencias.md`](docs/referencias.md).
