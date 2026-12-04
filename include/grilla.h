/*
 * grilla.h — la grilla hexagonal de densidades.
 *
 * Arreglo plano (fila por fila) con UNA celda de relleno en cada borde:
 * reservar (filas + 2) * (cols + 2) doubles. La celda (i, j) del mapa,
 * con 0 <= i < filas y 0 <= j < cols, vive en la posición (i + 1, j + 1).
 *
 * El relleno cumple dos roles:
 *   - En el borde del mapa: celdas fantasma con densidad 0 (frontera absorbente).
 *   - Entre procesadores BSP: las filas de relleno de arriba y abajo son el halo.
 *
 * Con el diseño B (halo de 2 filas) el relleno vertical tendría que ser 2:
 * dejar el ancho del halo como parámetro.
 */
#ifndef MPB_GRILLA_H
#define MPB_GRILLA_H

typedef struct {
    int filas;          /* filas propias (sin contar halo) */
    int cols;           /* columnas (sin contar relleno) */
    int halo;           /* filas de relleno arriba y abajo (1 en el diseño A) */
    double *v;          /* (filas + 2*halo) * (cols + 2) valores */
} Grilla;

/* Reserva la grilla con todo en 0. Devuelve 0 si todo salió bien. TODO */
int grilla_crear(Grilla *g, int filas, int cols, int halo);

/* Libera la memoria. TODO */
void grilla_liberar(Grilla *g);

/*
 * Puntero a la celda (i, j) en coordenadas con relleno.
 * Decidan si lo dejan como función o como macro (por rendimiento). TODO
 */
double *grilla_celda(Grilla *g, int i, int j);

/* Intercambia el contenido de dos grillas (doble buffer, sin copiar datos). TODO */
void grilla_intercambiar(Grilla *a, Grilla *b);

#endif
