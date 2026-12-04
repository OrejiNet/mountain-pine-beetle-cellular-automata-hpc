/*
 * io.h — salida de resultados para graficar y comparar.
 *
 * Formatos simples para que scripts/graficar.py los lea:
 *   - resultados/final.csv      : densidad de cada celda al final
 *   - resultados/series.csv     : anio, poblacion, infestadas
 *   - resultados/resumen.json   : parámetros, tiempos, hebras, procesadores
 */
#ifndef MPB_IO_H
#define MPB_IO_H

#include "grilla.h"
#include "params.h"
#include "simulacion.h"

/* Escribe las celdas propias (sin relleno) como CSV. TODO */
int guardar_csv(const Grilla *G, const char *ruta);

/* Escribe anio, poblacion e infestadas por año. TODO */
int guardar_series(const Resultado *r, int anios, const char *ruta);

/* Escribe parámetros y tiempos en JSON (para el benchmark). TODO */
int guardar_resumen(const Params *p, const Resultado *r, int hebras, int procesadores,
                    const char *ruta);

#endif
