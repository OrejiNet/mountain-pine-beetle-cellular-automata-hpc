/*
 * params.h — parámetros del modelo.
 *
 * Valores por defecto: Tabla 2 de Liu & Estep (2025).
 */
#ifndef MPB_PARAMS_H
#define MPB_PARAMS_H

#include <stdint.h>

typedef struct {
    /* Grilla y tiempo */
    int filas;          /* filas de la grilla hexagonal */
    int cols;           /* columnas */
    int anios;          /* pasos macroscópicos (1 paso = 1 año) */

    /* Regla 1: nacimiento y muerte dentro de la celda */
    double b;           /* natalidad (logística) */
    double d;           /* mortalidad (lineal) */
    int C;              /* capacidad de carga por celda */
    int N;              /* momentos (pasos chicos) por año */
    int M;              /* réplicas por celda */

    /* Reglas 2 y 3: dispersión */
    double gamma1;      /* fracción del exceso sobre el promedio que emigra */
    double gamma2;      /* fracción de los que emigran que sobrevive al viaje */
    double phi;         /* supervivencia base al colonizar una celda vacía */
    double rho;         /* supervivencia dependiente de la llegada */

    uint64_t semilla;   /* semilla del RNG por contador */
} Params;

/* Valores del paper. Uso:  Params p = PARAMS_POR_DEFECTO; */
#define PARAMS_POR_DEFECTO                                                      \
    ((Params){ .filas = 50, .cols = 50, .anios = 30,                            \
               .b = 1.0, .d = 0.2, .C = 100, .N = 100, .M = 20,                 \
               .gamma1 = 0.8, .gamma2 = 0.8, .phi = 1.0 / 3, .rho = 1.0 / 3,    \
               .semilla = 12345 })

/*
 * Revisa que los parámetros tengan sentido. Devuelve 0 si están bien, o
 * distinto de 0 e imprime el motivo. Ideas:
 *   - gamma1 y gamma2 en [0, 1]
 *   - phi + (pi/4) * rho <= 1        (para que p_S <= 1)
 *   - b*C/(4N) + d*C/N <= 1          (probabilidades de un momento)
 */
int params_validar(const Params *p);

#endif
