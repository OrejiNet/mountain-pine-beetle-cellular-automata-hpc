/*
 * io.h — salida de resultados para graficar y comparar.
 *
 * Formatos simples para que scripts/graficar.py los lea:
 *   - <salida>/final.csv      : densidad de cada celda al final (una fila por línea)
 *   - <salida>/series.csv     : anio,poblacion,infestadas
 *   - <salida>/resumen.json   : parámetros, tiempos, hebras, procesadores, diseño
 */
#ifndef MPB_IO_H
#define MPB_IO_H

#include <stdio.h>

#include "grilla.h"
#include "params.h"
#include "simulacion.h"

/* Crea la carpeta (y las intermedias) si no existe. 0 o -1. */
int crear_carpeta(const char *ruta);

/* Escribe las celdas propias (sin relleno) como CSV con %.17g. 0 o -1. */
int guardar_csv(const Grilla *G, const char *ruta);

/* Escribe anio,poblacion,infestadas para los años 0..anios. 0 o -1. */
int guardar_series(const Resultado *r, int anios, const char *ruta);

/*
 * Escribe parámetros y tiempos en JSON. `extra` (puede ser NULL) recibe el
 * archivo abierto para agregar campos propios (p.ej. métricas BSP); debe
 * escribir líneas de la forma  ,\n  "clave": valor
 */
int guardar_resumen(const Params *p, const Resultado *r, int hebras, int procesadores,
                    char diseno, const char *ruta,
                    void (*extra)(FILE *f, void *datos), void *datos);

#endif
