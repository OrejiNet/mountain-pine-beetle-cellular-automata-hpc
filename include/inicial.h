/*
 * inicial.h — condiciones iniciales (densidad de cada celda en el año 0).
 *
 * Las reglas no definen la densidad inicial: la elegimos nosotros.
 *   "centro"    un foco: la celda (filas/2, cols/2) con densidad 1
 *   "aleatorio" 5 focos con densidad 1 en celdas al azar (reproducibles con la semilla)
 *   "mancha"    disco central de radio filas/6 con densidades en [0.2, 0.8]
 *               (carga concentrada, para el experimento de desbalance)
 *   "uniforme"  todo el bosque ocupado, densidades al azar en [0.2, 0.8]
 *               (carga pareja, para medir rendimiento)
 *   otra cosa   ruta a un CSV con p->filas líneas de p->cols valores en [0, 1]
 * Se escribe sólo en las filas propias de G: las globales
 * [fila_global0, fila_global0 + G->filas).
 */
#ifndef MPB_INICIAL_H
#define MPB_INICIAL_H

#include "grilla.h"
#include "params.h"

/* Devuelve 0, o -1 e imprime el motivo (tipo desconocido, CSV inválido). */
int inicial_aplicar(Grilla *G, const Params *p, const char *tipo, int fila_global0);

#endif
