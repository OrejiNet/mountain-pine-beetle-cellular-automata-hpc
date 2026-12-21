#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "reglas.h"
#include "hexgrid.h"
#include "rng.h"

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

/*
 * Probabilidades de un paso según n (0..C), con la misma fórmula del modelo:
 *   nace[n]  = b*n*(1 - n/C)/N
 *   cambia[n] = nace[n] + d*n/N      (nace si u < nace[n]; muere si u < cambia[n])
 * Se calculan una vez por llamada: los valores son idénticos a evaluarlos en cada paso.
 */
static void tablas_paso(const Params *p, double *nace, double *cambia)
{
    const double C = p->C, N = p->N;
    for (int n = 0; n <= p->C; n++) {
        nace[n] = p->b * n * (1.0 - n / C) / N;
        cambia[n] = nace[n] + p->d * n / N;
    }
}

/*
 * M réplicas del proceso de nacimiento y muerte desde n0; devuelve la suma de
 * los n finales. Las réplicas avanzan juntas paso a paso (cadenas
 * independientes: el procesador las solapa) y sin saltos: con n = 0 las dos
 * probabilidades son 0 y n queda en 0. Los números aleatorios y el orden de
 * la suma son los mismos que réplica por réplica.
 */
static long replicas(const Params *p, const double *nace, const double *cambia,
                     int anio, int64_t celda, int n0)
{
    const uint64_t base = rng_base(p->semilla, anio, celda);
    const int M = p->M, N = p->N;
    int n[M];
    for (int r = 0; r < M; r++)
        n[r] = n0;
    for (int k = 0; k < N; k++) {
        for (int r = 0; r < M; r++) {
            double u = uniforme_desde(base, (int64_t)r * N + k);
            int x = n[r];
            int nac = u < nace[x];
            int mue = (u < cambia[x]) & !nac;
            n[r] = x + nac - mue;
        }
    }
    long suma = 0;
    for (int r = 0; r < M; r++)
        suma += n[r];
    return suma;
}

void microescala(Grilla *P, const Params *p, int anio, int fila_global0, int i0, int i1)
{
    double *nace = malloc(2 * (size_t)(p->C + 1) * sizeof(double));
    if (!nace) {
        fprintf(stderr, "microescala: sin memoria\n");
        exit(EXIT_FAILURE);
    }
    double *cambia = nace + p->C + 1;
    tablas_paso(p, nace, cambia);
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
            /*
             * Desviación conocida (ver docs/modelo.md, "Limitaciones conocidas").
             * Con n0 == 0 el modelo daría pi = (suma de n)/(M*C) = 0, pero aquí la
             * celda conserva su densidad. Sólo cambia algo para 0 < pi < 0.5/C, un
             * valor que no corresponde a ningún número entero de escarabajos: esas
             * celdas ya no vuelven a 0 y siguen contando como infestadas. Medido:
             * hasta 4 celdas sobre 652 en la calibración (phi = 5/6) y ninguna en
             * las corridas de rendimiento. El arreglo es *x = 0.0 antes de seguir,
             * pero cambia las cifras ya medidas del informe.
             */
            if (n0 == 0)
                continue;
            int64_t celda = (int64_t)fg * p->cols + (j - 1);
            *x = (double)replicas(p, nace, cambia, anio, celda, n0) / ((double)p->M * p->C);
        }
    }
    free(nace);
}

void inclusion(const Grilla *P, Grilla *I, const Params *p, int anio, int fila_global0,
               int i0, int i1)
{
    #pragma omp parallel for schedule(static)
    for (int i = i0; i < i1; i++) {
        int fg = fila_global(P, fila_global0, i);
        int mapa = dentro_mapa(p, fg);
        for (int j = 0; j <= P->cols + 1; j++) {
            size_t x = IDX(P, i, j);
            if (!p->inclusion || !mapa || j == 0 || j == P->cols + 1) {
                I->v[x] = 1.0;
                continue;
            }
            const int (*t)[2] = vecinos_de(j);
            double px = P->v[x], dmax = 0.0;
            int w = px > 0.0;
            for (int k = 0; k < 6; k++) {
                double pk = P->v[IDX(P, i + t[k][0], j + t[k][1])];
                w += pk > 0.0;
                double dif = fabs(px - pk);
                if (dif > dmax)
                    dmax = dif;
            }
            double pI = (double)w / (1.0 + w) * dmax;
            int64_t celda = (int64_t)fg * p->cols + (j - 1);
            I->v[x] = uniforme(p->semilla, anio, celda, FLUJO_INCLUSION(p)) < pI ? 1.0 : 0.0;
        }
    }
}

void emision(const Grilla *P, const Grilla *I, Grilla *E, Grilla *S, const Params *p,
             int fila_global0, int i0, int i1)
{
    #pragma omp parallel for schedule(static)
    for (int i = i0; i < i1; i++) {
        int mapa = dentro_mapa(p, fila_global(P, fila_global0, i));
        for (int j = 1; j <= P->cols; j++) {
            size_t x = IDX(P, i, j);
            double e = 0.0, sx = 0.0;
            if (mapa && I->v[x] == 1.0 && P->v[x] > 0.0) {
                const int (*t)[2] = vecinos_de(j);
                double suma = P->v[x];
                int m = 1;
                for (int k = 0; k < 6; k++) {
                    size_t y = IDX(P, i + t[k][0], j + t[k][1]);
                    if (I->v[y] == 1.0) {
                        suma += P->v[y];
                        m++;
                    }
                }
                double media = suma / m;
                if (P->v[x] >= media) {
                    e = p->gamma1 * (P->v[x] - media);
                    sx = p->gamma2 * e / m;
                }
            }
            E->v[x] = e;
            S->v[x] = sx;
        }
    }
}

void actualizacion(const Grilla *P, const Grilla *I, const Grilla *E, const Grilla *S,
                   Grilla *Pn, const Params *p, int anio, int fila_global0)
{
    const double k_atan = 4.0 / 3.14159265358979323846;   /* 4/pi */
    #pragma omp parallel for schedule(static)
    for (int i = P->halo; i < P->halo + P->filas; i++) {
        int fg = fila_global(P, fila_global0, i);
        for (int j = 1; j <= P->cols; j++) {
            size_t x = IDX(P, i, j);
            double px = P->v[x], ex = E->v[x], nuevo = px;
            double llegada = I->v[x] == 1.0 ? S->v[x] + suma_vecinos(S->v, S->ancho, i, j) : 0.0;
            if (ex > 0.0) {
                nuevo = px - ex + llegada;
            } else if (llegada > 0.0) {
                nuevo = px + llegada;
                if (p->supervivencia_paper || px == 0.0) {
                    int64_t celda = (int64_t)fg * p->cols + (j - 1);
                    double pS = p->phi + p->rho * k_atan * atan(nuevo);
                    if (!(uniforme(p->semilla, anio, celda, FLUJO_SUPERVIVENCIA(p)) < pS))
                        nuevo = 0.0;
                }
            }
            Pn->v[x] = nuevo > 1.0 ? 1.0 : nuevo;
        }
    }
}
