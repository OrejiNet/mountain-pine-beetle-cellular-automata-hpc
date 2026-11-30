# Paralelización híbrida: BSP + OpenMP

El autómata es un **stencil**: el estado nuevo de cada celda depende sólo de ella y de sus vecinas en el paso anterior.

$$E^{(t+1)}[i,j] = f\big(E^{(t)}[i,j],\ V^{(t)}[i,j]\big)$$

El esquema híbrido es:

- **BSP entre procesadores** (memoria distribuida): la grilla se reparte en franjas y el programa avanza en superpasos.
- **OpenMP dentro de cada procesador** (memoria compartida): el cómputo local se reparte entre hebras.

## Reglas a respetar

1. **Doble buffer.** Leer de `P(t)` y escribir en `P(t+1)`; al final del año se intercambian. Si no, una celda puede leer a una vecina ya actualizada (condición de carrera).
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

G y L son parámetros de la máquina y se miden en el clúster Xi con un programa de prueba.

## Reparto y halos

La grilla de R × C se reparte en **franjas de filas**, una por procesador. Cada uno guarda una fila extra arriba y abajo (el halo) con la copia de la fila borde de su vecino.

```
       proc 0              proc 1              proc 2
   ┌──────────────┐    ┌──────────────┐    ┌──────────────┐
   │ halo (ceros) │    │ halo ← p0    │    │ halo ← p1    │
   │ filas 0..k   │    │ filas k..m   │    │ filas m..R   │
   │ halo ← p1    │    │ halo ← p2    │    │ halo (ceros) │
   └──────────────┘    └──────────────┘    └──────────────┘
```

En los extremos del mapa, el halo queda en 0: es la frontera absorbente del modelo.

## Diseño A: halo de 1 fila, 2 superpasos por año

```
# cada procesador p = bsp_pid(), cada año:
# ---- superpaso 1 ----
microescala(P)              # omp parallel for
bsp_send(p-1, P[primera fila]); bsp_send(p+1, P[última fila])
bsp_sync()
leer_halos(P)               # bsp_get_message()
# ---- superpaso 2 ----
emision(P, E)               # omp parallel for
bsp_send(p±1, filas borde de E)
bsp_sync()
leer_halos(E)
actualizacion(P, E, Pn)     # omp parallel for
P, Pn = Pn, P
```

Hacen falta dos barreras: la emisión necesita los vecinos de P ya actualizados por la microescala, y la actualización necesita lo que emiten los vecinos (E). Las estadísticas del año viajan con los mensajes del superpaso siguiente.

$$T_{\text{año}}^{A} = w_{\text{micro}} + w_{\text{disp}} + 2\,(2C\cdot G + L)$$

## Diseño B: halo de 2 filas, 1 superpaso por año

Si cada procesador recibe **dos** filas de cada vecino, puede calcular por su cuenta la microescala y la emisión de la primera fila de halo. Así le basta una sola barrera al año, a cambio de recalcular 2 filas extra.

$$T_{\text{año}}^{B} = w' + 4C\cdot G + L, \qquad w' > w_{\text{micro}} + w_{\text{disp}}$$

B conviene cuando L es grande frente al costo de recalcular 2C celdas. Comparar A y B con los G y L medidos en Xi es uno de los experimentos.

**Ojo con la microescala en el diseño B:** es estocástica. Para que dos procesadores calculen igual la misma celda de borde, el RNG tiene que ser por contador (regla 3).

## Escalamiento

- w baja como (R·C)/p, pero h = 2C (o 4C) y L no bajan. Con p grande, la comunicación y la sincronización pesan cada vez más.
- Dentro de cada procesador, OpenMP reduce w sin agregar mensajes ni barreras BSP.

## Desbalance de carga

La microescala se salta las celdas vacías (no pueden crecer). Si la plaga se concentra en una franja, el procesador que la tiene define w = máx y los demás esperan en `bsp_sync()`.

Experimentos propuestos:

- Bosque ocupado entero (carga pareja) contra un foco central (carga concentrada).
- Medir w, h y la espera en la barrera de cada procesador.
- Reparto cíclico de filas en vez de bloques.
- Dentro de cada procesador, `schedule(dynamic)` de OpenMP contra el reparto estático.

## Experimentos de rendimiento

- Escalamiento fuerte con 1, 2, 4, 8 y 16 núcleos: sólo OpenMP, sólo BSP e híbrido (por ejemplo 4 procesadores × 4 hebras).
- Medición de G y L en el clúster Xi.
- Diseño A contra diseño B.
- Script: `slurm/escalamiento.slurm`.

## Lenguaje: C

Confirmado con el profesor: la implementación es en **C**, con OpenMP literal (`#pragma omp parallel for`) y una biblioteca BSP tipo BSPlib.

Consecuencias:

- El cómputo local se paraleliza con directivas OpenMP.
- Las primitivas BSP (`bsp_send`, `bsp_sync`) vienen de la biblioteca.
- El esqueleto actual en `src/escarabajos/` está en Python y hay que portarlo a C; queda como referencia del modelo.
- El clúster Xi trae GCC 11.3 y OpenMPI 4.0.4, suficiente para OpenMP y para BSPonMPI.
