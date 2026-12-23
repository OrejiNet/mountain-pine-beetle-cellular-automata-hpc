/*
 * simulacion.h — bucle de simulación en un solo procesador (sin BSP).
 *
 * Secuencial y OpenMP son el mismo código: con OMP_NUM_THREADS=1 corre en
 * serie. Es la referencia contra la que se comparan las versiones paralelas.
 */
#ifndef MPB_SIMULACION_H
#define MPB_SIMULACION_H

#include "grilla.h"
#include "params.h"

typedef struct {
    double *poblacion;      /* suma de densidades al final de cada año; [0] = inicial (anios + 1) */
    int *infestadas;        /* celdas con densidad > 0 al final de cada año (anios + 1) */
    double t_microescala;   /* segundos acumulados por etapa (omp_get_wtime) */
    double t_emision;       /* inclusión + emisión */
    double t_actualizacion;
    double t_total;
} Resultado;

/* Filas de halo de P que necesita cada diseño: 'S' (secuencial) y 'A': 1 + inc; 'B': 2 + inc. */
int halo_necesario(const Params *p, char diseno);

/* Población (suma en orden de columnas) y celdas infestadas de cada fila propia. */
void estadisticas_filas(const Grilla *P, double *pob_fila, int *inf_fila);

/*
 * Corre p->anios años desde la grilla inicial P (creada con
 * halo_necesario(p, 'S')), que queda con el estado final.
 *   por año: microescala -> inclusion -> emision -> actualizacion -> intercambiar
 * Las sumas de r se hacen por fila y luego en serie en orden de filas, así
 * no dependen del número de hebras. Devuelve 0 o -1 (sin memoria).
 */
int simular(const Params *p, Grilla *P, Resultado *r);

/*
 * Igual que simular, pero llama a al_anio(P, anio, r, ctx) con el estado del
 * año 0 y al final de cada año (para la vista en vivo). El tiempo que toma
 * al_anio no se cuenta en r->t_total. al_anio puede ser NULL.
 */
typedef void (*AlAnio)(const Grilla *P, int anio, const Resultado *r, void *ctx);
int simular_cada_anio(const Params *p, Grilla *P, Resultado *r, AlAnio al_anio, void *ctx);

/* Libera los arreglos del resultado. */
void resultado_liberar(Resultado *r);

#endif
