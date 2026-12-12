/*
 * hexgrid.h — vecindad en la grilla hexagonal.
 *
 * Convención: hexágonos "flat-top" en columnas; las columnas IMPARES DEL MAPA
 * están desplazadas media celda hacia abajo. Los 6 vecinos dependen de la
 * paridad de la columna del mapa c. En coordenadas con relleno la columna es
 * j = c + 1, así que la paridad se toma de (j - 1), nunca de j.
 *
 * Como el reparto entre procesadores BSP es por filas, la columna local y la
 * global coinciden y la fila global no influye en la vecindad.
 *
 * La vecindad completa V(x) son 7 celdas: la celda y sus 6 vecinos.
 */
#ifndef MPB_HEXGRID_H
#define MPB_HEXGRID_H

/* Desplazamientos (di, dj) de los 6 vecinos, según la paridad de la columna del mapa. */
extern const int VECINOS_PAR[6][2];
extern const int VECINOS_IMPAR[6][2];

/* Tabla de vecinos para la columna con relleno j. */
static inline const int (*vecinos_de(int j))[2]
{
    return ((j - 1) & 1) ? VECINOS_IMPAR : VECINOS_PAR;
}

/*
 * Suma de los 6 vecinos de (i, j), en coordenadas con relleno, en el orden de
 * la tabla (orden fijo: secuencial, OpenMP y BSP coinciden bit a bit).
 */
double suma_vecinos(const double *v, int ancho, int i, int j);

#endif
