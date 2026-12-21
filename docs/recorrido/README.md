# Recorrido por el código

Explicación del código del proyecto, pieza por pieza, pensada para entenderlo
desde cero (y para preparar la presentación y las preguntas del profesor).

## Cómo está escrito cada capítulo

Cada pieza tiene **dos niveles** y al final un **puente** entre ellos:

1. **Nivel alto** — qué problema resuelve esa parte y cuáles son las ideas que
   hay que retener. Sin una sola línea de código.
2. **Nivel bajo** — el código entero, línea por línea, con los detalles de C que
   importan y los que son trampa.
3. **El puente** — una tabla que dice en qué línea exacta vive cada idea del
   nivel alto.

**Regla de escritura:** cada término nuevo se define donde aparece por primera
vez, aunque sea de pasada y aunque "todo el mundo sepa qué es". Nada de dar por
sabido *halo*, *hebra*, *doble buffer* o *RNG*. Si un término pertenece a una
pieza posterior, se da una definición corta y se dice en cuál se ve completo.

## El orden, y por qué

De adentro hacia afuera: primero dónde se guardan los datos, después cómo se
recorren los vecinos, de dónde sale el azar, las reglas, el año completo, y
recién al final BSP y los programas. **Cada pieza usa sólo las anteriores**, así
que no hace falta adelantarse nunca.

| # | Pieza | Archivos | Estado |
|---|---|---|---|
| 1 | [Parámetros y grilla](01-parametros-y-grilla.md) | `params.h`, `params.c`, `grilla.h`, `grilla.c` | escrita |
| 2 | Vecindad hexagonal | `hexgrid.h`, `hexgrid.c` | pendiente |
| 3 | Azar reproducible | `rng.h`, `rng.c` | pendiente |
| 4 | Las tres reglas | `reglas.h`, `reglas.c` | pendiente |
| 5 | El bucle de un procesador | `simulacion.h`, `simulacion.c` | pendiente |
| 6 | BSP: halos y diseños A y B | `bsp_sim.h`, `bsp_sim.c` | pendiente |
| 7 | Los programas y la calibración | `apps/`, `patron.c`, `cli.c`, `io.c`, `inicial.c` | pendiente |

## Sobre los números de línea

Las líneas citadas corresponden al estado del repositorio en el commit
`4f93d20` (más el comentario agregado en `src/reglas.c` sobre la desviación de
la microescala). **Los números de línea envejecen**: si algo no calza, buscar
por el nombre de la función en vez de confiar en el número.

## Qué no está acá

- **El modelo** (las ecuaciones, los parámetros del paper, las decisiones de
  modelación): [`../modelo.md`](../modelo.md).
- **La estrategia de paralelización** (BSP, costo, halos, experimentos):
  [`../paralelizacion.md`](../paralelizacion.md).
- **Los resultados y su discusión**: [`../../informe/`](../../informe/).

Este recorrido es sobre **el código**: por qué está escrito así y no de otra
forma.
