/*
 * calibrar — simulaciones para la calibración bayesiana (problema inverso estocástico).
 *
 * Sortea K muestras (gamma1, phi) uniformes en el dominio de Liu y Estep
 * (gamma1 en [0.6, 1], phi en [1/6, 5/6]) y corre R réplicas de cada una desde
 * un foco de 7 celdas (centro + 6 vecinas, densidad 0.5). Escribe, por muestra,
 * el promedio sobre réplicas de las tres estadísticas del patrón final
 * (patron.h). Las muestras se reparten entre hebras OpenMP con
 * schedule(dynamic), una tarea por par (muestra, réplica); cada simulación corre en serie. La réplica r de la
 * muestra k usa la semilla S + k*R + r, así el CSV no depende de las hebras.
 *
 *   calibrar --muestras K --replicas R --anios T --foco FILA,COL [--filas 30 --cols 30]
 *            [--semilla S] --salida archivo.csv
 */
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grilla.h"
#include "hexgrid.h"
#include "params.h"
#include "patron.h"
#include "rng.h"
#include "simulacion.h"

#define G1_MIN 0.6
#define G1_MAX 1.0
#define PHI_MIN (1.0 / 6)
#define PHI_MAX (5.0 / 6)
#define DENSIDAD_FOCO 0.5
#define ANIO_MUESTRAS (-2)   /* flujo propio del RNG para sortear las muestras */

typedef struct {
    double gamma1, phi;
    double afectadas, densidad, complejidad;   /* promedios sobre réplicas */
} Muestra;

static void ayuda(void)
{
    fprintf(stderr, "uso: calibrar --muestras K --replicas R --anios T --foco FILA,COL\n"
                    "                [--filas 30] [--cols 30] [--semilla S] --salida archivo.csv\n");
}

static int entero(const char *s, int *x)
{
    char *fin;
    long v = strtol(s, &fin, 10);
    if (*s == '\0' || *fin != '\0' || v < 0 || v > 100000000)
        return -1;
    *x = (int)v;
    return 0;
}

/* Foco de 7 celdas centrado en la celda (f, c) del mapa; las vecinas fuera del mapa se omiten. */
static void poner_foco(Grilla *P, int f, int c)
{
    int j = c + 1;
    P->v[IDX(P, P->halo + f, j)] = DENSIDAD_FOCO;
    const int (*vec)[2] = vecinos_de(j);
    for (int k = 0; k < 6; k++) {
        int fi = f + vec[k][0], jj = j + vec[k][1];
        if (fi >= 0 && fi < P->filas && jj >= 1 && jj <= P->cols)
            P->v[IDX(P, P->halo + fi, jj)] = DENSIDAD_FOCO;
    }
}

/* Corre una réplica; devuelve 0 o -1 (sin memoria). */
static int replica(const Params *p, int foco_f, int foco_c, int *a, double *dm, double *cx)
{
    Grilla P;
    Resultado r;
    if (grilla_crear(&P, p->filas, p->cols, halo_necesario(p, 'S')))
        return -1;
    poner_foco(&P, foco_f, foco_c);
    if (simular(p, &P, &r)) {
        grilla_liberar(&P);
        return -1;
    }
    patron_estadisticas(&P, a, dm, cx);
    resultado_liberar(&r);
    grilla_liberar(&P);
    return 0;
}

int main(int argc, char **argv)
{
    Params base = PARAMS_POR_DEFECTO;
    base.filas = 30; base.cols = 30;
    base.ps_saturado = 1;            /* phi + rho > 1: p_S > 1 = supervivencia segura */
    int K = -1, R = -1, foco_f = -1, foco_c = -1;
    const char *salida = NULL;

    for (int k = 1; k < argc; k++) {
        const char *a = argv[k], *v = k + 1 < argc ? argv[k + 1] : NULL;
        int ok = v != NULL;
        if (!ok) { ayuda(); return 2; }
        if (strcmp(a, "--muestras") == 0)      ok = entero(v, &K) == 0 && K > 0;
        else if (strcmp(a, "--replicas") == 0) ok = entero(v, &R) == 0 && R > 0;
        else if (strcmp(a, "--anios") == 0)    ok = entero(v, &base.anios) == 0;
        else if (strcmp(a, "--filas") == 0)    ok = entero(v, &base.filas) == 0;
        else if (strcmp(a, "--cols") == 0)     ok = entero(v, &base.cols) == 0;
        else if (strcmp(a, "--semilla") == 0)  { int s; ok = entero(v, &s) == 0; base.semilla = (uint64_t)s; }
        else if (strcmp(a, "--foco") == 0)     ok = sscanf(v, "%d,%d", &foco_f, &foco_c) == 2;
        else if (strcmp(a, "--salida") == 0)   salida = v;
        else ok = 0;
        if (!ok) { fprintf(stderr, "opción inválida: %s %s\n", a, v); ayuda(); return 2; }
        k++;
    }
    if (K < 0 || R < 0 || !salida || foco_f < 0 || foco_f >= base.filas || foco_c < 0 || foco_c >= base.cols) {
        ayuda();
        return 2;
    }
    base.phi = PHI_MAX; base.gamma1 = G1_MAX;
    if (params_validar(&base))
        return 2;
    FILE *f = fopen(salida, "w");      /* se abre antes de simular: una ruta mala no bota la corrida */
    if (!f) { perror(salida); return 1; }

    Muestra *m = malloc((size_t)K * sizeof *m);
    if (!m) { fprintf(stderr, "sin memoria\n"); fclose(f); return 1; }
    for (int k = 0; k < K; k++) {
        m[k].gamma1 = G1_MIN + (G1_MAX - G1_MIN) * uniforme(base.semilla, ANIO_MUESTRAS, k, 0);
        m[k].phi = PHI_MIN + (PHI_MAX - PHI_MIN) * uniforme(base.semilla, ANIO_MUESTRAS, k, 1);
    }

    omp_set_max_active_levels(1);    /* las reglas dentro de cada simulación corren en serie */
    /* Una tarea por par (muestra, réplica): con 1 tarea por muestra las más caras (phi alto)
     * quedaban al final y las demás hebras esperaban. Cada réplica guarda sus estadísticas y
     * se suman después en orden de réplica: el CSV no depende de las hebras. */
    long total = (long)K * R;
    double *est = malloc((size_t)total * 3 * sizeof *est);
    if (!est) { fprintf(stderr, "sin memoria\n"); free(m); fclose(f); return 1; }
    int error = 0;
    double t0 = omp_get_wtime();
#pragma omp parallel for schedule(dynamic)
    for (long t = 0; t < total; t++) {
        int k = (int)(t / R), r = (int)(t % R);
        Params p = base;
        p.gamma1 = m[k].gamma1;
        p.phi = m[k].phi;
        p.semilla = base.semilla + (uint64_t)k * R + r;
        int a; double dm, cx;
        if (replica(&p, foco_f, foco_c, &a, &dm, &cx)) {
#pragma omp atomic write
            error = 1;
            continue;
        }
        est[3 * t] = a; est[3 * t + 1] = dm; est[3 * t + 2] = cx;
    }
    for (int k = 0; k < K; k++) {
        double sa = 0, sd = 0, sc = 0;
        for (int r = 0; r < R; r++) {
            const double *e = est + 3 * ((long)k * R + r);
            sa += e[0]; sd += e[1]; sc += e[2];
        }
        m[k].afectadas = sa / R; m[k].densidad = sd / R; m[k].complejidad = sc / R;
    }
    free(est);
    double t = omp_get_wtime() - t0;
    if (error) { fprintf(stderr, "sin memoria\n"); free(m); fclose(f); return 1; }

    fprintf(f, "k,gamma1,phi,afectadas,densidad,complejidad\n");
    for (int k = 0; k < K; k++)
        fprintf(f, "%d,%.17g,%.17g,%.17g,%.17g,%.17g\n", k, m[k].gamma1, m[k].phi,
                m[k].afectadas, m[k].densidad, m[k].complejidad);
    fclose(f);
    printf("t_total=%.6f hebras=%d muestras=%d replicas=%d\n", t, omp_get_max_threads(), K, R);
    free(m);
    return 0;
}
