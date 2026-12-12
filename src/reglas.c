#include <math.h>

#include "reglas.h"
#include "hexgrid.h"
#include "rng.h"
#include "pendiente.h"

#ifdef _OPENMP
#include <omp.h>
#endif

/* Fila global de la fila con relleno i. */
static inline int fila_global(const Grilla *G, int fila_global0, int i)
{
    return fila_global0 + (i - G->halo);
}

static inline int dentro_mapa(const Params *p, int fg)
{
    return fg >= 0 && fg < p->filas;
}

/* M réplicas del proceso de nacimiento y muerte desde n0; devuelve la suma de los n finales. */
static long replicas(const Params *p, int anio, int64_t celda, int n0)
{
    const double C = p->C, N = p->N;
    long suma = 0;
    for (int r = 0; r < p->M; r++) {
        int n = n0;
        for (int k = 0; k < p->N && n > 0; k++) {
            double u = uniforme(p->semilla, anio, celda, (int64_t)r * p->N + k);
            double pn = p->b * n * (1.0 - n / C) / N;
            if (u < pn)
                n++;
            else if (u < pn + p->d * n / N)
                n--;
        }
        suma += n;
    }
    return suma;
}

void microescala(Grilla *P, const Params *p, int anio, int fila_global0, int i0, int i1)
{
#ifdef _OPENMP
    omp_set_schedule(p->schedule_dinamico ? omp_sched_dynamic : omp_sched_static, 0);
#endif
    #pragma omp parallel for schedule(runtime)
    for (int i = i0; i < i1; i++) {
        int fg = fila_global(P, fila_global0, i);
        if (!dentro_mapa(p, fg))
            continue;
        for (int j = 1; j <= P->cols; j++) {
            double *x = &P->v[IDX(P, i, j)];
            int n0 = (int)lround(*x * p->C);
            if (n0 == 0)
                continue;
            int64_t celda = (int64_t)fg * p->cols + (j - 1);
            *x = (double)replicas(p, anio, celda, n0) / ((double)p->M * p->C);
        }
    }
}

void inclusion(const Grilla *P, Grilla *I, const Params *p, int anio, int fila_global0,
               int i0, int i1)
{ PENDIENTE("inclusion"); }

void emision(const Grilla *P, const Grilla *I, Grilla *E, Grilla *S, const Params *p,
             int fila_global0, int i0, int i1)
{ PENDIENTE("emision (regla 2)"); }

void actualizacion(const Grilla *P, const Grilla *I, const Grilla *E, const Grilla *S,
                   Grilla *Pn, const Params *p, int anio, int fila_global0)
{ PENDIENTE("actualizacion (regla 3)"); }
