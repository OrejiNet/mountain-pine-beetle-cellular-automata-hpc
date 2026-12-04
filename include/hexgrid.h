/*
 * hexgrid.h — vecindad en la grilla hexagonal.
 *
 * Coordenadas "offset" por columnas: las columnas impares están desplazadas
 * media celda hacia abajo. Cada celda tiene 6 vecinos y cuáles son depende de
 * la paridad de su columna GLOBAL (como en la figura 2 del paper). Como el
 * reparto entre procesadores es por filas, la columna local y la global
 * coinciden.
 *
 * La vecindad completa son 7 celdas: la celda y sus 6 vecinos.
 */
#ifndef MPB_HEXGRID_H
#define MPB_HEXGRID_H

/*
 * Desplazamientos (di, dj) de los 6 vecinos para columnas pares e impares.
 * TODO: completar en hexgrid.c y verificar que la vecindad sea simétrica
 *       (si A es vecino de B, B es vecino de A).
 */
extern const int VECINOS_PAR[6][2];
extern const int VECINOS_IMPAR[6][2];

/*
 * Suma de las densidades de los 6 vecinos de la celda (i, j), en coordenadas
 * con relleno. Fijen un orden de suma: así los resultados secuencial,
 * OpenMP y BSP coinciden bit a bit. TODO
 */
double suma_vecinos(const double *v, int ancho, int i, int j);

#endif
