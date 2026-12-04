#include <bsp.h>

#include "bsp_sim.h"
#include "reglas.h"
#include "inicial.h"
#include "io.h"
#include "pendiente.h"

#ifdef _OPENMP
#include <omp.h>
#endif

void reparto_filas(int filas, int nprocs, int pid, int *inicio, int *fin)
{
    PENDIENTE("reparto_filas");
}

void enviar_halos(Grilla *A)
{
    /* bsp_put() al halo del vecino (DRMA) o bsp_send() (BSMP) */
    PENDIENTE("enviar_halos");
}

void leer_halos(Grilla *A)
{
    /* sólo con BSMP: bsp_qsize(), bsp_get_tag(), bsp_move() */
    PENDIENTE("leer_halos");
}

int simular_bsp(const Params *p, char diseno, const char *inicial, const char *salida)
{
    /* Medir con bsp_time(). */
    PENDIENTE("simular_bsp");
}
