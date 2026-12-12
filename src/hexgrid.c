#include <stddef.h>

#include "hexgrid.h"

/* Columna par del mapa: los vecinos laterales están en la fila i-1 y en la i. */
const int VECINOS_PAR[6][2] = {{-1, 0}, {+1, 0}, {-1, -1}, {0, -1}, {-1, +1}, {0, +1}};
/* Columna impar del mapa (bajada media celda): laterales en la fila i y en la i+1. */
const int VECINOS_IMPAR[6][2] = {{-1, 0}, {+1, 0}, {0, -1}, {+1, -1}, {0, +1}, {+1, +1}};

double suma_vecinos(const double *v, int ancho, int i, int j)
{
    const int (*t)[2] = vecinos_de(j);
    double s = 0.0;
    for (int k = 0; k < 6; k++)
        s += v[(size_t)(i + t[k][0]) * (size_t)ancho + (size_t)(j + t[k][1])];
    return s;
}
