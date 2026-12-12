/*
 * grilla.h — la grilla hexagonal de densidades.
 *
 * Arreglo plano (fila por fila) con relleno: `halo` filas arriba y abajo y
 * UNA columna a cada lado. Total: (filas + 2*halo) * (cols + 2) doubles.
 * La celda (k, c) del mapa propio (0 <= k < filas, 0 <= c < cols) vive en la
 * posición con relleno (k + halo, c + 1).
 *
 * El relleno cumple dos roles:
 *   - En el borde del mapa: celdas auxiliares con densidad 0 (frontera absorbente).
 *   - Entre procesadores BSP: las filas de relleno de arriba y abajo son el halo.
 *
 * El ancho del halo depende del diseño (ver halo_necesario en simulacion.h):
 * 1 + inc en el secuencial y en el diseño A, 2 + inc en el diseño B.
 */
#ifndef MPB_GRILLA_H
#define MPB_GRILLA_H

#include <stddef.h>

typedef struct {
    int filas;          /* filas propias (sin contar halo) */
    int cols;           /* columnas del mapa (sin contar relleno) */
    int halo;           /* filas de relleno arriba y abajo */
    int ancho;          /* cols + 2 */
    double *v;          /* (filas + 2*halo) * ancho valores */
} Grilla;

/* Índice plano de (i, j) en coordenadas con relleno. */
#define IDX(g, i, j) ((size_t)(i) * (size_t)(g)->ancho + (size_t)(j))

/* Reserva la grilla con todo en 0. Devuelve 0 si todo salió bien, -1 si no. */
int grilla_crear(Grilla *g, int filas, int cols, int halo);

/* Libera la memoria y deja g->v en NULL. */
void grilla_liberar(Grilla *g);

/* Intercambia dos grillas (doble buffer, sin copiar datos). */
void grilla_intercambiar(Grilla *a, Grilla *b);

/* Copia src en dst (mismas dimensiones). */
void grilla_copiar(Grilla *dst, const Grilla *src);

#endif
