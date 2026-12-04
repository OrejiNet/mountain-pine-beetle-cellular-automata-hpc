/*
 * simulacion.h — bucle de simulación en un solo procesador (sin BSP).
 *
 * Secuencial y OpenMP son el mismo código: con OMP_NUM_THREADS=1 (o compilando
 * sin -fopenmp) corre en serie. Es la referencia contra la que se comparan las
 * versiones paralelas.
 */
#ifndef MPB_SIMULACION_H
#define MPB_SIMULACION_H

#include "grilla.h"
#include "params.h"

typedef struct {
    double *poblacion;      /* suma de densidades al final de cada año (anios + 1) */
    int *infestadas;        /* celdas con densidad > 0 al final de cada año */
    double t_microescala;   /* segundos acumulados por etapa (omp_get_wtime) */
    double t_emision;
    double t_actualizacion;
    double t_total;
} Resultado;

/*
 * Corre p->anios años desde la grilla inicial P (que queda con el estado final).
 *   por año: microescala -> emision -> actualizacion -> intercambiar P y Pn
 * Registrar población, celdas infestadas y tiempos por etapa.
 * TODO
 */
int simular(const Params *p, Grilla *P, Resultado *r);

/* Libera los arreglos del resultado. TODO */
void resultado_liberar(Resultado *r);

#endif
