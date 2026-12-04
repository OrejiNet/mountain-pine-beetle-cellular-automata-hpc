/*
 * rng.h — números aleatorios reproducibles en paralelo.
 *
 * Problema: con rand() o un generador por hebra, el resultado cambia según
 * cuántas hebras o procesadores se usen, y no se puede comparar la versión
 * paralela con la secuencial. Además rand() no es seguro entre hebras.
 *
 * Idea: generador "por contador". Cada número sale de aplicar un hash
 * (por ejemplo SplitMix64) a (semilla, año, celda global, flujo), así que la
 * celda (i, j) usa siempre los mismos números, sin importar quién la calcule.
 * En el diseño B de BSP es obligatorio: dos procesadores recalculan las mismas
 * celdas de borde y tienen que obtener lo mismo.
 *
 * Flujos sugeridos por celda y año:
 *   - Regla 1: flujo = replica * N + momento   (M * N números)
 *   - Regla 3: flujo = M * N                   (sorteo de colonización)
 */
#ifndef MPB_RNG_H
#define MPB_RNG_H

#include <stdint.h>

/* U(0, 1) determinista. celda = fila_global * cols + columna. TODO */
double uniforme(uint64_t semilla, int anio, int64_t celda, int64_t flujo);

#endif
