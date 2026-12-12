/*
 * patron.h — estadísticas de un patrón de dispersión (calibración, Liu y Estep §3.3 y §4.3).
 *
 *   afectadas      = celdas del mapa con densidad > 0 (Na)
 *   densidad_media = suma de densidades / (filas * cols)
 *   complejidad    = (6 Na - sum_a n_a) / Na, con n_a = vecinas afectadas de la celda a
 *                    (número de aristas de borde por celda afectada); 0 si Na = 0.
 * Sólo se miran celdas del mapa: el halo y el exterior no cuentan como vecinos afectados.
 */
#ifndef MPB_PATRON_H
#define MPB_PATRON_H

#include "grilla.h"

void patron_estadisticas(const Grilla *P, int *afectadas, double *densidad_media, double *complejidad);

#endif
