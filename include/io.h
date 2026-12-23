/*
 * io.h — salida de resultados para graficar y comparar.
 *
 * Formatos simples para que scripts/graficar.py los lea:
 *   - <salida>/final.csv      : densidad de cada celda al final (una fila por línea)
 *   - <salida>/series.csv     : anio,poblacion,infestadas
 *   - <salida>/resumen.json   : parámetros, tiempos, hebras, procesadores, diseño
 *   - <salida>/evolucion.csv  : anio,fila,col,densidad de las celdas con escarabajos
 *                               (sólo con --evolucion; la usa scripts/bosque3d.py)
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
 * El mapa de cada año: una línea por celda con densidad > 0 (filas y columnas
 * desde 0, densidad con %.17g). evolucion_abrir crea la carpeta y escribe el
 * encabezado (NULL si falla); evolucion_anio agrega un año; evolucion_cerrar
 * devuelve 0, o -1 si alguna escritura falló.
 */
FILE *evolucion_abrir(const char *carpeta);
void evolucion_anio(FILE *f, const Grilla *G, int anio);
int evolucion_cerrar(FILE *f);

/*
 * Escribe parámetros y tiempos en JSON. `extra` (puede ser NULL) recibe el
 * archivo abierto para agregar campos propios (p.ej. métricas BSP); debe
 * escribir líneas de la forma  ,\n  "clave": valor
 */
int guardar_resumen(const Params *p, const Resultado *r, int hebras, int procesadores,
                    char diseno, const char *ruta,
                    void (*extra)(FILE *f, void *datos), void *datos);

#endif
