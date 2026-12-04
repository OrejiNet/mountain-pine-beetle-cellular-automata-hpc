/*
 * bsp_sim.h — simulación BSP + OpenMP con BSPlib (BSPonMPI sobre OpenMPI).
 *
 * Modelo BSP (Valiant 1990; material del curso, Prof. Marín):
 *   p procesadores con memoria local; el programa avanza en SUPERPASOS:
 *     1. cómputo local (aquí, con hebras OpenMP)
 *     2. comunicación
 *     3. barrera bsp_sync(): lo comunicado está disponible al empezar el
 *        superpaso siguiente
 *   Costo de un superpaso: w + h*G + L
 *
 * Reparto: franjas de filas, una por procesador (bsp_pid()). Cada procesador
 * tiene `halo` filas extra arriba y abajo; en los extremos del mapa quedan en 0.
 *
 * Dos formas de mandar los halos con BSPlib (elijan una y justifíquenla):
 *   a) DRMA: registrar la grilla con bsp_push_reg() y escribir las filas
 *      borde directamente en el halo del vecino con bsp_put().
 *   b) BSMP: bsp_send() de las filas borde y, después del bsp_sync(), leerlas
 *      con bsp_qsize() / bsp_get_tag() / bsp_move(). Es lo más parecido al
 *      pseudocódigo del curso (bsp_send / bsp_get_message).
 *
 * Diseño A (halo de 1 fila): 2 superpasos por año
 *   superpaso 1: microescala -> enviar halos de P -> bsp_sync
 *   superpaso 2: emision     -> enviar halos de E -> bsp_sync -> actualizacion
 *   T_anio = w_micro + w_disp + 2 * (2C*G + L)
 * Diseño B (halo de 2 filas): 1 superpaso por año, recalculando 2 filas extra
 *   T_anio = w' + 4C*G + L
 */
#ifndef MPB_BSP_SIM_H
#define MPB_BSP_SIM_H

#include "grilla.h"
#include "params.h"

/* Filas [*inicio, *fin) que le tocan al procesador pid, lo más parejo posible. TODO */
void reparto_filas(int filas, int nprocs, int pid, int *inicio, int *fin);

/* Manda las `halo` primeras filas propias al vecino de arriba y las `halo`
 * últimas al de abajo (con bsp_put o bsp_send). TODO */
void enviar_halos(Grilla *A);

/* Sólo con BSMP: después de bsp_sync(), copia los mensajes recibidos al halo. TODO */
void leer_halos(Grilla *A);

/*
 * Simulación completa dentro de la región SPMD (entre bsp_begin y bsp_end).
 * diseno = 'A' o 'B'. El procesador 0 junta el resultado final.
 * Registrar por procesador y superpaso: w (cómputo), h (celdas enviadas) y
 * el tiempo de espera en bsp_sync(), para el análisis de costo y desbalance.
 * TODO
 */
int simular_bsp(const Params *p, char diseno, const char *inicial, const char *salida);

#endif
