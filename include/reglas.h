/*
 * reglas.h — las tres reglas de transición (un año).
 *
 * Orden dentro de un año (Liu & Estep 2025):
 *   1. microescala   : nacimientos y muertes dentro de cada celda
 *   2. emision       : cuánto emigra de cada celda
 *   3. actualizacion : reparto de lo emitido + colonización de celdas vacías
 *
 * Paralelización con OpenMP: cada función recorre las filas propias con
 *     #pragma omp parallel for
 * Reglas para que no haya condiciones de carrera (ver docs/paralelizacion.md):
 *   - Doble buffer: actualizacion lee de P y escribe en Pn.
 *   - Gather, no scatter: cada celda SUMA lo que le llega de sus vecinas.
 *   - Azar con rng.h (por contador), nunca con rand().
 *
 * fila_inicio = fila global de la primera fila propia (0 sin BSP). Se usa
 * para el RNG, que trabaja con índices globales.
 */
#ifndef MPB_REGLAS_H
#define MPB_REGLAS_H

#include "grilla.h"
#include "params.h"

/*
 * Regla 1 (en sitio: cada celda sólo se lee y escribe a sí misma).
 * Para cada celda:
 *   n = round(pi * C)                     (si n == 0, la celda sigue vacía)
 *   repetir M réplicas de N momentos:
 *       nace uno con prob.  b * n * (1 - n/C) / N
 *       muere uno con prob. d * n / N
 *   pi nuevo = promedio de n / C
 * Ojo: las celdas vacías se pueden saltar (no crecen), pero eso genera
 * desbalance de carga; prueben schedule(static) contra schedule(dynamic).
 * TODO
 */
void microescala(Grilla *P, const Params *p, int anio, int fila_inicio);

/*
 * Regla 2. Necesita los halos de P actualizados.
 *   media = (pi + suma de las 6 vecinas) / 7
 *   E = gamma1 * (pi - media) si pi > media; si no, 0
 * TODO
 */
void emision(const Grilla *P, Grilla *E, const Params *p);

/*
 * Regla 3. Necesita los halos de E actualizados. Escribe el año t+1 en Pn.
 *   llegada = gamma2 / 7 * (E propia + suma de E de las 6 vecinas)
 *   celda infestada: Pn = P - E + llegada
 *   celda vacía:     se coloniza (Pn = llegada) con prob. phi + rho * atan(llegada)
 *   al final, si Pn > 1, queda en 1
 * TODO
 */
void actualizacion(const Grilla *P, const Grilla *E, Grilla *Pn,
                   const Params *p, int anio, int fila_inicio);

#endif
