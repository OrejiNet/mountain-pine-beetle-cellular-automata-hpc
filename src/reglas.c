#include "reglas.h"
#include "hexgrid.h"
#include "rng.h"
#include "pendiente.h"

#ifdef _OPENMP
#include <omp.h>
#endif

void microescala(Grilla *P, const Params *p, int anio, int fila_inicio)
{
    /* #pragma omp parallel for schedule(...) sobre las filas propias */
    PENDIENTE("microescala (regla 1)");
}

void emision(const Grilla *P, Grilla *E, const Params *p)
{
    /* #pragma omp parallel for sobre las filas propias */
    PENDIENTE("emision (regla 2)");
}

void actualizacion(const Grilla *P, const Grilla *E, Grilla *Pn,
                   const Params *p, int anio, int fila_inicio)
{
    /* #pragma omp parallel for sobre las filas propias (gather, doble buffer) */
    PENDIENTE("actualizacion (regla 3)");
}
