![Mountain pine beetle — cellular automata HPC](docs/img/portada.png)

# Mountain Pine Beetle Cellular Automata HPC 🪲🌲

Proyecto del curso de Computación Paralela (USACH). Simulación de la expansión del **escarabajo del pino de montaña** (*Dendroctonus ponderosae*) con un autómata celular estocástico multiescala, con una paralelización híbrida **BSP + OpenMP**: superpasos BSP entre procesadores (memoria distribuida, con halos) y hebras OpenMP dentro de cada uno (memoria compartida).

Modelo base: [Liu & Estep (2025), *Royal Society Open Science*](https://doi.org/10.1098/rsos.241934) ([PDF en el repo](docs/papers/Liu_Estep_2025_RSOS.pdf), licencia CC BY 4.0).

> **Estado:** esqueleto del proyecto. Las funciones tienen firma, documentación y `TODO`, pero aún no están implementadas.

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
src/escarabajos/
  params.py       parámetros del modelo (Tabla 2 del paper)
  hexgrid.py      vecindad en grilla hexagonal
  rng.py          números aleatorios reproducibles en paralelo
  reglas.py       microescala, emisión y actualización
  simulacion.py   bucle en un procesador (NumPy, Numba, Numba paralelo)
  bsp_sim.py      bucle BSP: primitivas, reparto por filas, halos, diseños A y B
  inicial.py      condiciones iniciales
  viz.py          gráficos, GIF y curvas de escalamiento
scripts/          simular.py, simular_bsp.py, benchmark.py
tests/            tests planificados (marcados como skip)
datos/            mapas de entrada (.npy)
resultados/       salidas (no se versionan)
docs/             modelo, paralelización, referencias
  papers/         paper base en PDF
  presentacion/   presentación HTML (reglas, demo en vivo, BSP + OpenMP)
```

## Instalación

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

**Lenguaje: C** (confirmado con el profesor). OpenMP literal (`#pragma omp parallel for`) más una biblioteca BSP tipo BSPlib.

**Todo se ejecuta localmente**, en una sola máquina multinúcleo: no hay clúster. GCC con OpenMP para las hebras y BSPonMPI sobre OpenMPI para los procesadores BSP, que conviven en la misma máquina.

> El esqueleto de `src/` todavía está en Python: queda portarlo a C. Mientras tanto sirve como referencia ejecutable del modelo.

## Uso previsto

```bash
python scripts/simular.py --rows 50 --cols 50 --steps 60 --gif
NUMBA_NUM_THREADS=4 python scripts/simular.py --backend numba-par --rows 400 --cols 400
mpiexec -n 4 python scripts/simular_bsp.py --rows 400 --cols 400 --diseno A
python scripts/benchmark.py --modo bsp --max 8
pytest -q
```

## Plan de trabajo

**Modelo**
- [ ] `hexgrid`: vecinos y coordenadas
- [ ] `rng`: RNG por contador
- [ ] `reglas`: microescala, emisión, actualización
- [ ] `simulacion`: versión NumPy de referencia
- [ ] Resolver las decisiones pendientes de `docs/modelo.md`

**Paralelización**
- [x] Lenguaje confirmado con el profesor: C + OpenMP + BSPlib
- [ ] Portar el esqueleto de Python a C
- [ ] OpenMP: cómputo local con hebras (`#pragma omp parallel for`)
- [ ] BSP: primitivas, reparto de filas, halos y superpasos (diseño A)
- [ ] Diseño B: halo de 2 filas, 1 superpaso por año
- [ ] Versión híbrida BSP + OpenMP
- [ ] (Opcional) Dask

**Experimentos**
- [ ] Tests de consistencia: OpenMP y BSP iguales al secuencial
- [ ] Medir G y L en la máquina local
- [ ] Escalamiento fuerte local, hasta los núcleos físicos, y comparación de los diseños A y B
- [ ] Análisis de desbalance de carga
- [ ] Calibración con la imagen aérea real (ScienceBase)

**Entrega**
- [ ] Visualizaciones (PNG, GIF, curvas de speedup)
- [ ] Informe

## Equipo

Cristopher Angulo · Estrella Parraguez · Pablo Figueroa

## Referencias

Ver [`docs/referencias.md`](docs/referencias.md).
