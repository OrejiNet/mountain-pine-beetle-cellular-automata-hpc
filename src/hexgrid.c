#include "hexgrid.h"
#include "pendiente.h"

/* TODO: los 6 desplazamientos (di, dj) para columnas pares e impares. */
const int VECINOS_PAR[6][2] = {{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}};
const int VECINOS_IMPAR[6][2] = {{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}};

double suma_vecinos(const double *v, int ancho, int i, int j)
{
    PENDIENTE("suma_vecinos");
}
