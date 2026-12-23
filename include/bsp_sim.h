/*
 * bsp_sim.h — simulación BSP + OpenMP con BSPlib (BSPonMPI sobre OpenMPI).
 *
 * Modelo BSP (Valiant 1990): p procesadores con memoria local; el programa
 * avanza en SUPERPASOS: cómputo local (aquí, con hebras OpenMP), comunicación
 * y barrera bsp_sync(). Costo de un superpaso: w + h*G + L.
 *
 * Reparto: bloques de filas, uno por procesador (bsp_pid()). Cada procesador
 * tiene `halo` filas extra arriba y abajo; en los extremos del mapa quedan en 0.
 * Halos con BSMP: bsp_send de las filas borde y, tras bsp_sync, bsp_qsize /
 * bsp_get_tag / bsp_move (lo más parecido al pseudocódigo del curso).
 *
 * Con inc = 1 si hay inclusión estocástica, 0 si no (n = columnas):
 * Diseño A (halo de P = 1 + inc): 2 superpasos por año
 *   superpaso 1: microescala -> enviar 1+inc filas de P -> bsp_sync
 *   superpaso 2: inclusión y emisión -> enviar 1 fila de S -> bsp_sync -> actualización
 *   T_anio = w_micro + w_disp + 2(1+inc)n*G + 2n*G + 2L
 * Diseño B (halo de P = 2 + inc): 1 superpaso por año, recalculando las filas de halo
 *   enviar 2+inc filas de P -> bsp_sync -> microescala, inclusión y emisión
 *   (propias + halo) -> actualización
 *   T_anio = w' + 2(2+inc)n*G + L
 *
 * Ninguna llamada bsp_* ocurre dentro de una región omp parallel.
 */
#ifndef MPB_BSP_SIM_H
#define MPB_BSP_SIM_H

#include "grilla.h"
#include "params.h"
#include "simulacion.h"

/* Filas globales [*inicio, *fin) del procesador pid: bloques, los primeros
 * filas % nprocs procesadores reciben una fila más. */
void reparto_filas(int filas, int nprocs, int pid, int *inicio, int *fin);

/* bsp_send de las nfilas primeras filas propias a pid-1 y de las nfilas
 * últimas a pid+1. id identifica la grilla en leer_halos. Devuelve los doubles
 * enviados (para h). */
long enviar_halos(const Grilla *A, int nfilas, int id);

/* Tras bsp_sync(): copia cada mensaje de halo al halo de grillas[id]. */
void leer_halos(Grilla *const *grillas, int ngrillas, int nfilas);

/* Métricas acumuladas de un procesador. */
typedef struct {
    double w;           /* segundos de cómputo local */
    double espera;      /* segundos dentro de bsp_sync() */
    double t_total;     /* segundos del bucle de años */
    long h;             /* doubles enviados en total */
    int filas;          /* filas propias */
} MetricasBSP;

/*
 * Simulación completa; la llaman todos los procesadores dentro de la región
 * SPMD (entre bsp_begin y bsp_end). diseno = 'A' o 'B'.
 * En pid 0: final0 recibe la grilla global final (se crea con halo 1),
 * r0 las series y tiempos (t_total = máximo entre procesadores) y m_todos
 * (arreglo de bsp_nprocs()) las métricas de cada procesador. En los demás
 * procesadores pueden ser NULL. Devuelve 0, o -1 en todos los procesadores
 * si el reparto no alcanza para el halo o la condición inicial falla.
 */
int simular_bsp(const Params *p, char diseno, const char *inicial, Grilla *final0,
                Resultado *r0, MetricasBSP *m_todos);

/*
 * Igual que simular_bsp, pero al final de cada año (y en el año 0) pid 0 junta
 * el mapa completo y llama a al_anio (ver simulacion.h). Todos los procesadores
 * deben pasar al_anio NULL, o todos no NULL; ctx sólo se usa en pid 0. Agrega
 * superpasos por año que no se cuentan en las métricas ni en t_total.
 */
int simular_bsp_cada_anio(const Params *p, char diseno, const char *inicial, Grilla *final0,
                          Resultado *r0, MetricasBSP *m_todos, AlAnio al_anio, void *ctx);

#endif
