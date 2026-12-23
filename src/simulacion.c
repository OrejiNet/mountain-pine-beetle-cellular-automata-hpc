#include <stdlib.h>

#include "simulacion.h"
#include "reglas.h"

#ifdef _OPENMP
#include <omp.h>
static double ahora(void) { return omp_get_wtime(); }
#else
#include <time.h>
static double ahora(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + 1e-9 * t.tv_nsec;
}
#endif

int halo_necesario(const Params *p, char diseno)
{
    int inc = p->inclusion ? 1 : 0;
    return (diseno == 'B' ? 2 : 1) + inc;
}

void estadisticas_filas(const Grilla *P, double *pob_fila, int *inf_fila)
{
    #pragma omp parallel for schedule(static)
    for (int k = 0; k < P->filas; k++) {
        int i = k + P->halo;
        double s = 0.0;
        int inf = 0;
        for (int j = 1; j <= P->cols; j++) {
            double v = P->v[IDX(P, i, j)];
            s += v;
            inf += v > 0.0;
        }
        pob_fila[k] = s;
        inf_fila[k] = inf;
    }
}

/* Totales del año en serie, en orden de filas (no depende de las hebras). */
static void registrar(const Grilla *P, double *pob_fila, int *inf_fila, Resultado *r, int anio)
{
    estadisticas_filas(P, pob_fila, inf_fila);
    double s = 0.0;
    int inf = 0;
    for (int k = 0; k < P->filas; k++) {
        s += pob_fila[k];
        inf += inf_fila[k];
    }
    r->poblacion[anio] = s;
    r->infestadas[anio] = inf;
}

int simular(const Params *p, Grilla *P, Resultado *r)
{
    return simular_cada_anio(p, P, r, NULL, NULL);
}

int simular_cada_anio(const Params *p, Grilla *P, Resultado *r, AlAnio al_anio, void *ctx)
{
    const int n = P->filas, h = P->halo;
    Grilla I, E, S, Pn;
    int err = grilla_crear(&I, n, P->cols, h) | grilla_crear(&E, n, P->cols, h) |
              grilla_crear(&S, n, P->cols, h) | grilla_crear(&Pn, n, P->cols, h);
    r->poblacion = malloc((size_t)(p->anios + 1) * sizeof(double));
    r->infestadas = malloc((size_t)(p->anios + 1) * sizeof(int));
    double *pob_fila = malloc((size_t)n * sizeof(double));
    int *inf_fila = malloc((size_t)n * sizeof(int));
    r->t_microescala = r->t_emision = r->t_actualizacion = r->t_total = 0.0;
    if (err || !r->poblacion || !r->infestadas || !pob_fila || !inf_fila) {
        err = -1;
        goto fin;
    }

    double t0 = ahora(), t_aviso = 0.0;
    registrar(P, pob_fila, inf_fila, r, 0);
    if (al_anio) {
        double ta = ahora();
        al_anio(P, 0, r, ctx);
        t_aviso += ahora() - ta;
    }
    for (int a = 0; a < p->anios; a++) {
        double t1 = ahora();
        microescala(P, p, a, 0, h, h + n);
        double t2 = ahora();
        inclusion(P, &I, p, a, 0, h - 1, h + n + 1);
        emision(P, &I, &E, &S, p, 0, h, h + n);
        double t3 = ahora();
        actualizacion(P, &I, &E, &S, &Pn, p, a, 0);
        grilla_intercambiar(P, &Pn);
        double t4 = ahora();
        r->t_microescala += t2 - t1;
        r->t_emision += t3 - t2;
        r->t_actualizacion += t4 - t3;
        registrar(P, pob_fila, inf_fila, r, a + 1);
        if (al_anio) {
            double ta = ahora();
            al_anio(P, a + 1, r, ctx);
            t_aviso += ahora() - ta;
        }
    }
    r->t_total = ahora() - t0 - t_aviso;

fin:
    grilla_liberar(&I); grilla_liberar(&E); grilla_liberar(&S); grilla_liberar(&Pn);
    free(pob_fila);
    free(inf_fila);
    return err ? -1 : 0;
}

void resultado_liberar(Resultado *r)
{
    free(r->poblacion);
    free(r->infestadas);
    r->poblacion = NULL;
    r->infestadas = NULL;
}
