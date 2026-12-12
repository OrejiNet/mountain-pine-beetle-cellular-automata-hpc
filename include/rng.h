/*
 * rng.h — números aleatorios reproducibles en paralelo.
 *
 * Con rand() o un generador por hebra, el resultado cambia según cuántas
 * hebras o procesadores se usen, y no se puede comparar la versión paralela
 * con la secuencial (además rand() no es seguro entre hebras).
 *
 * Generador "por contador": cada número sale de aplicar un hash (SplitMix64)
 * a (semilla, año, celda global, flujo), así que la celda (i, j) usa siempre
 * los mismos números, sin importar quién la calcule. En el diseño B de BSP es
 * obligatorio: dos procesadores recalculan las mismas celdas de borde.
 *
 * Flujos por celda y año:
 *   - Regla 1:      replica * N + paso             (M * N números)
 *   - Inclusión:    FLUJO_INCLUSION(p)    = M * N
 *   - Supervivencia FLUJO_SUPERVIVENCIA(p) = M * N + 1
 *   - Condiciones iniciales usan anio = ANIO_INICIAL.
 */
#ifndef MPB_RNG_H
#define MPB_RNG_H

#include <stdint.h>

#define FLUJO_INCLUSION(p)     ((int64_t)(p)->M * (p)->N)
#define FLUJO_SUPERVIVENCIA(p) (FLUJO_INCLUSION(p) + 1)
#define ANIO_INICIAL (-1)

/* U(0, 1) determinista, en [0, 1). celda = fila_global * cols + columna. */
double uniforme(uint64_t semilla, int anio, int64_t celda, int64_t flujo);

#endif
