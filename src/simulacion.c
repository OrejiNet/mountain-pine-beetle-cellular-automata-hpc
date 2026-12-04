#include "simulacion.h"
#include "reglas.h"
#include "pendiente.h"

#ifdef _OPENMP
#include <omp.h>
#endif

int simular(const Params *p, Grilla *P, Resultado *r)
{
    /* Medir con omp_get_wtime(), no con clock(): clock() suma el tiempo de
     * todas las hebras y el speedup saldría mal. */
    PENDIENTE("simular");
}

void resultado_liberar(Resultado *r)
{
    PENDIENTE("resultado_liberar");
}
