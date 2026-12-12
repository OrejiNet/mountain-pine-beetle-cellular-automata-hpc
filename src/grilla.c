#include <stdlib.h>
#include <string.h>

#include "grilla.h"

int grilla_crear(Grilla *g, int filas, int cols, int halo)
{
    g->filas = filas;
    g->cols = cols;
    g->halo = halo;
    g->ancho = cols + 2;
    g->v = calloc((size_t)(filas + 2 * halo) * (size_t)g->ancho, sizeof(double));
    return g->v ? 0 : -1;
}

void grilla_liberar(Grilla *g)
{
    free(g->v);
    g->v = NULL;
}

void grilla_intercambiar(Grilla *a, Grilla *b)
{
    Grilla t = *a;
    *a = *b;
    *b = t;
}

void grilla_copiar(Grilla *dst, const Grilla *src)
{
    memcpy(dst->v, src->v,
           (size_t)(src->filas + 2 * src->halo) * (size_t)src->ancho * sizeof(double));
}
