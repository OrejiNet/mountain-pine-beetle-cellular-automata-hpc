/*
 * simular_bsp.c — simulación BSP + OpenMP con BSPlib (BSPonMPI).
 *
 * Uso previsto (todo en la misma máquina; p * hebras <= núcleos físicos):
 *   mpirun -np 4 ./build/simular_bsp --filas 800 --cols 800 --diseno A
 *   OMP_NUM_THREADS=2 mpirun -np 4 ./build/simular_bsp --diseno B
 *
 * Opciones previstas: las de simular, más
 *   --diseno A|B     A: halo de 1 fila, 2 superpasos/año. B: halo de 2 filas, 1 superpaso/año.
 *
 * Estructura estándar de un programa BSPlib: bsp_init() con la función SPMD,
 * y dentro de ella bsp_begin(p) ... bsp_end().
 */
#include <stdio.h>
#include <string.h>
#include <bsp.h>

#include "params.h"
#include "bsp_sim.h"
#include "pendiente.h"

static int g_argc;
static char **g_argv;

static void spmd(void)
{
    bsp_begin(bsp_nprocs());

    Params p = PARAMS_POR_DEFECTO;
    (void)p;
    (void)g_argc;
    (void)g_argv;

    /* TODO:
     *   1. leer argumentos (g_argc, g_argv), incluido --diseno
     *   2. simular_bsp(&p, diseno, inicial, salida)
     *   3. el procesador 0 imprime w, h y la espera en bsp_sync() de cada uno
     */
    PENDIENTE("spmd de simular_bsp");

    bsp_end();
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        puts("Uso: mpirun -np P simular_bsp [opciones de simular] [--diseno A|B]");
        return 0;
    }
    g_argc = argc;
    g_argv = argv;
    bsp_init(spmd, argc, argv);
    spmd();
    return 0;
}
