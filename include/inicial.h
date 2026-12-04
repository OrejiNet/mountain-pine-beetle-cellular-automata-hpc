/*
 * inicial.h — condiciones iniciales (densidad de cada celda en el año 0).
 *
 * Las reglas no definen la densidad inicial: la elegimos nosotros.
 *   - Experimentos de paralelización: un foco, varios focos o todo el bosque.
 *   - Calibración (como en el paper, §4.3.2): un mapa sacado de la imagen
 *     aérea, guardado como CSV en datos/.
 * Todas escriben sobre la grilla GLOBAL (sin BSP) o sobre las filas propias
 * [fila_inicio, fila_inicio + G->filas) cuando se usan dentro de BSP.
 */
#ifndef MPB_INICIAL_H
#define MPB_INICIAL_H

#include <stdint.h>
#include "grilla.h"

/* Un foco: la celda central con densidad 1, todo lo demás en 0. TODO */
void inicial_foco_central(Grilla *G, int filas_globales, int cols, int fila_inicio);

/* k focos al azar, reproducibles con la semilla. TODO */
void inicial_focos_aleatorios(Grilla *G, int filas_globales, int cols, int fila_inicio,
                              int k, uint64_t semilla);

/* Todo el bosque ocupado (densidades al azar en [0.2, 0.8]): carga pareja,
 * para medir rendimiento sin el efecto de las celdas vacías. TODO */
void inicial_bosque_infestado(Grilla *G, int cols, int fila_inicio, uint64_t semilla);

/* Lee un mapa desde CSV (por ejemplo la imagen aérea procesada). TODO */
int inicial_desde_csv(Grilla *G, const char *ruta, int fila_inicio);

#endif
