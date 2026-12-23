# Paralelización híbrida: BSP + OpenMP

El autómata es un **stencil**: el estado nuevo de cada celda sale de la misma fórmula, aplicada a ella y a un conjunto fijo de vecinas cercanas, con los valores del paso anterior.

$$\pi_{ij}(t+1) = f\big(\pi_{ij}(t),\ V_{ij}(t)\big)$$

Donde $\pi_{ij}(t)$ es la densidad de la celda $(i,j)$ en el año $t$ (la misma de [`modelo.md`](modelo.md)), $V_{ij}(t)$ son sus vecinas cercanas en ese mismo año, y $\pi(t)$ sin índices es la grilla completa.

**Hasta dónde llegan las vecinas cercanas.** Ninguna regla mira más allá de las 6 vecinas de la celda, pero en un año se encadenan tres lecturas de vecinas: la inclusión, la emisión y la actualización. Por eso el valor nuevo puede depender de celdas a distancia 3, o a distancia 2 sin inclusión estocástica. El conjunto es fijo, así que sigue siendo un stencil. Ese alcance es el ancho del halo del diseño B.

El esquema híbrido es:

- **BSP entre procesadores** (memoria distribuida): la grilla se reparte en franjas y el programa avanza en superpasos.
- **OpenMP dentro de cada procesador** (memoria compartida): el cómputo local se reparte entre hebras.

## Reglas a respetar

1. **Doble buffer.** Leer de $\pi(t)$ y escribir en $\pi(t+1)$; al final del año se intercambian. Si no, una celda puede leer a una vecina ya actualizada (condición de carrera).
2. **Gather, no scatter.** Cada celda suma lo que le llega de sus vecinas, en vez de "empujar" su emisión hacia ellas. Así cada hebra escribe sólo en sus propias celdas y no hacen falta candados.
3. **Números aleatorios reproducibles.** Un RNG por contador, hash(semilla, año, celda, flujo), hace que el resultado no dependa del número de hebras ni de procesadores, y permite comparar contra la versión secuencial.

## El modelo BSP

Un computador BSP son p procesadores con memoria local, unidos por una red (Valiant 1990; material del curso). Cada **superpaso** tiene tres fases:

1. **Cómputo** sobre datos locales.
2. **Envío de mensajes** con `bsp_send(destino, mensaje)`.
3. **Barrera** `bsp_sync()`: al empezar el superpaso siguiente, los mensajes están disponibles con `bsp_get_message()`.

El costo de un superpaso es **w + h·G + L**:

- **w:** cómputo del procesador más cargado (máximo sobre los p procesadores).
- **h:** máximo de mensajes enviados o recibidos por un procesador.
- **G:** costo de comunicar una unidad de mensaje.
- **L:** costo de la sincronización.

G y L son parámetros de la máquina y se miden con un programa de prueba en la misma máquina donde se corre todo.

> **Ojo con medirlos localmente.** Al correr los p procesadores BSP en un solo computador, los mensajes no salen a una red: van por memoria compartida o por loopback. G y L salen bastante más chicos que en un clúster, así que el término de comunicación pesa menos de lo que pesaría de verdad. Hay que decirlo en el informe: la comparación entre diseños queda inclinada hacia el que ahorra cómputo, no hacia el que ahorra mensajes.

## Reparto y halos

La grilla de R filas × n columnas se reparte en **franjas de filas**, una por procesador (los primeros R mod p reciben una fila más). Cada uno guarda filas extra arriba y abajo (el halo) con la copia de las filas borde de su vecino. Usamos $n$ para las columnas porque $C$ es la capacidad de carga del modelo. Los halos se mandan con BSMP: `bsp_send` de las filas borde y, tras `bsp_sync`, `bsp_qsize`/`bsp_get_tag`/`bsp_move`.

**Ancho del halo.** Con inclusión estocástica (`inc = 1`), saber si una celda del halo está incluida exige mirar una fila más allá, así que la inclusión agrega una fila: el diseño A usa $1 + inc$ filas de $\pi$ y el diseño B $2 + inc$.

```
       proc 0              proc 1              proc 2
   ┌──────────────┐    ┌──────────────┐    ┌──────────────┐
   │ halo (ceros) │    │ halo ← p0    │    │ halo ← p1    │
   │ filas 0..k   │    │ filas k..m   │    │ filas m..R   │
   │ halo ← p1    │    │ halo ← p2    │    │ halo (ceros) │
   └──────────────┘    └──────────────┘    └──────────────┘
```

En los extremos del mapa, el halo queda en 0: es la frontera absorbente del modelo.

## Diseño A: halo de 1 + inc filas, 2 superpasos por año

```
# cada procesador p = bsp_pid(), cada año:
# ---- superpaso 1 ----
microescala(P)                      # omp parallel for, filas propias
bsp_send(p±1, 1+inc filas borde de P)
bsp_sync()
leer_halos(P)                       # bsp_qsize / bsp_get_tag / bsp_move
# ---- superpaso 2 ----
inclusion(P, I)                     # filas propias ± 1 (usa el halo de P)
emision(P, I, E, S)                 # filas propias
bsp_send(p±1, fila borde de S)      # lo que cada celda entrega a sus vecinas
bsp_sync()
leer_halos(S)
actualizacion(P, I, E, S, Pn)       # filas propias
P, Pn = Pn, P
```

Hacen falta dos barreras: la emisión necesita los vecinos de P ya actualizados por la microescala, y la actualización necesita lo que entregan las vecinas (S). Basta mandar S: E e I sólo se usan en la propia celda.

$$T_{\text{año}}^{A} = w_{\text{micro}} + w_{\text{disp}} + 2(1+inc)\,n\cdot G + 2n\cdot G + 2L$$

## Diseño B: halo de 2 + inc filas, 1 superpaso por año

Si cada procesador recibe **dos** filas de P de cada vecino (tres con inclusión) **antes** de la microescala, puede calcular por su cuenta la microescala, la inclusión y la emisión de las filas de halo que necesita. Le basta una sola barrera al año, a cambio de recalcular $2(2+inc)$ filas extra.

```
bsp_send(p±1, 2+inc filas borde de P); bsp_sync(); leer_halos(P)
microescala(P)        # filas propias + todo el halo
inclusion(P, I)       # filas propias ± 2
emision(P, I, E, S)   # filas propias ± 1
actualizacion(P, I, E, S, Pn); P, Pn = Pn, P
```

$$T_{\text{año}}^{B} = w' + 2(2+inc)\,n\cdot G + L, \qquad w' > w_{\text{micro}} + w_{\text{disp}}$$

B conviene cuando L es grande frente al costo de recalcular el halo. Ambos diseños exigen al menos `halo` filas propias por procesador (si no, el programa avisa y termina).

**Ojo con la microescala en el diseño B:** es estocástica. Para que dos procesadores calculen igual la misma celda de borde, el RNG tiene que ser por contador (regla 3). Los tests (`make test-bsp`) comprueban que A y B, con 1, 2 y 3 procesadores, dan la misma grilla y las mismas series que el secuencial, bit a bit.

## Escalamiento

- w baja como (R·n)/p, pero h (del orden de n por superpaso) y L no bajan. Con p grande, la comunicación y la sincronización pesan cada vez más.
- Dentro de cada procesador, OpenMP reduce w sin agregar mensajes ni barreras BSP.

## Desbalance de carga

La microescala se salta las celdas vacías (no pueden crecer). Si la plaga se concentra en una franja, el procesador que la tiene define w = máx y los demás esperan en `bsp_sync()`.

Experimentos propuestos:

- Bosque ocupado entero (carga pareja) contra un foco central (carga concentrada).
- Medir w, h y la espera en la barrera de cada procesador.
- *Descartado:* reparto cíclico de filas. Cada fila necesitaría como halo filas de otros dos procesadores, así que h crecería de O(n) a O(R·n/p) por superpaso.
- Dentro de cada procesador, `schedule(dynamic)` de OpenMP contra el reparto estático.

## Experimentos de rendimiento

**Tamaño base:** grilla de 256 × 256, 200 años, inicial `uniforme` (bosque ocupado entero), semilla 12345. En la máquina de las mediciones (i9-11900K, 8 núcleos) tarda ≈ 55 s con 1 hebra y ≈ 7,5 s con 8.

Todo se corre en una sola máquina multinúcleo. Eso fija el techo: el escalamiento llega hasta los **núcleos físicos** disponibles, y p × hebras no debería pasar de las hebras de hardware (se mide 4 × 8 sólo para mostrarlo), porque en cuanto hay más, el tiempo que se mide es de competencia por la CPU y la curva de speedup deja de significar algo.

- Escalamiento fuerte de 1 núcleo hasta el máximo de la máquina: sólo OpenMP, sólo BSP y todas las combinaciones p × h hasta 16, más 4 × 8.
- **Afinidad:** OpenMP solo con `OMP_PLACES=cores OMP_PROC_BIND=close`. BSP con `mpirun --bind-to none -x OMP_NUM_THREADS` y **sin** `OMP_PROC_BIND`: con *binding* por defecto OpenMPI puede atar cada proceso a un núcleo y amontonar ahí sus hebras, y con `OMP_PROC_BIND` cada proceso ataría sus hebras a los mismos primeros núcleos.
- Las mediciones están en `resultados/benchmark_i9/` (su `LEEME.md` explica cuáles se usan y con qué scripts se hicieron). `scripts/experimentos.sh` mide la máquina en que se corra.
- Medición de G y L en la misma máquina, con la advertencia de más arriba.
- Diseño A contra diseño B.
- Conviene fijar la frecuencia de la CPU o al menos repetir cada medición varias veces y quedarse con la mediana: en un equipo de escritorio el turbo y el térmico mueven los tiempos más que el paralelismo.

## Lenguaje: C

Confirmado con el profesor: la implementación es en **C**, con OpenMP literal (`#pragma omp parallel for`) y una biblioteca BSP tipo BSPlib.

Consecuencias:

- El cómputo local se paraleliza con directivas OpenMP.
- Las primitivas BSP (`bsp_send`, `bsp_sync`) vienen de la biblioteca.
- Código: cabeceras en `include/`, implementación en `src/`, ejecutables en `apps/` y un `Makefile` con los objetivos `make` (secuencial/OpenMP), `make bsp` (BSPlib), `make test` y `make test-bsp`.
- Halos con BSMP (`bsp_send` y, tras `bsp_sync`, `bsp_qsize`/`bsp_get_tag`/`bsp_move`), lo más parecido al pseudocódigo del curso. La alternativa DRMA (`bsp_push_reg` + `bsp_put`) no ahorra nada aquí: los halos son pocos mensajes grandes.
- Tiempos: `omp_get_wtime()` dentro de cada procesador y `bsp_time()` entre procesadores. Nunca `clock()`, que suma el tiempo de todas las hebras.
- No hay clúster: todo corre en una máquina local, con GCC (OpenMP viene incluido) y BSPonMPI sobre OpenMPI.
