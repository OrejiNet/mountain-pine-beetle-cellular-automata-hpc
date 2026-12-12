/*
 * test_modelo.c — tests del modelo secuencial/OpenMP. Correr con:  make test
 *
 * Cada test es una función que devuelve 1 (pasa) o 0 (falla). Los que
 * todavía no tienen implementación aparecen como SKIP (correr == NULL).
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "params.h"
#include "grilla.h"
#include "hexgrid.h"
#include "rng.h"
#include "reglas.h"

#define CHECK(cond)                                                             \
    do {                                                                        \
        if (!(cond)) {                                                          \
            fprintf(stderr, "    falla: %s (%s:%d)\n", #cond, __FILE__, __LINE__); \
            return 0;                                                           \
        }                                                                       \
    } while (0)

typedef struct {
    const char *nombre;
    const char *que_verifica;
    int (*correr)(void);        /* NULL = todavía no implementado (SKIP) */
} Test;

/* ---------------------------------------------------------------- params */

static int t_params_por_defecto_validos(void)
{
    Params p = PARAMS_POR_DEFECTO;
    CHECK(params_validar(&p) == 0);
    return 1;
}

static int t_params_invalidos(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.phi = 0.8; p.rho = 0.3;
    CHECK(params_validar(&p) != 0);
    p = PARAMS_POR_DEFECTO;
    p.gamma1 = 1.5;
    CHECK(params_validar(&p) != 0);
    p = PARAMS_POR_DEFECTO;
    p.N = 10;               /* b*C/(4N) + d*C/N = 2.5 + 2 > 1 */
    CHECK(params_validar(&p) != 0);
    return 1;
}

/* ---------------------------------------------------------------- grilla */

static int t_grilla_crear_ceros(void)
{
    Grilla g;
    CHECK(grilla_crear(&g, 5, 7, 2) == 0);
    CHECK(g.ancho == 9);
    CHECK(g.filas == 5 && g.cols == 7 && g.halo == 2);
    size_t total = (size_t)(5 + 2 * 2) * 9;
    for (size_t k = 0; k < total; k++)
        CHECK(g.v[k] == 0.0);
    /* celda (0,0) del mapa vive en (halo, 1) */
    CHECK(IDX(&g, 2, 1) == (size_t)2 * 9 + 1);
    g.v[total - 1] = 1.0;           /* el último elemento es accesible */
    grilla_liberar(&g);
    CHECK(g.v == NULL);
    return 1;
}

/* --------------------------------------------------------------- hexgrid */

/* ¿(ni, nj) (con relleno) está entre los 6 vecinos de (i, j)? */
static int es_vecino(int i, int j, int ni, int nj)
{
    const int (*t)[2] = vecinos_de(j);
    for (int k = 0; k < 6; k++)
        if (i + t[k][0] == ni && j + t[k][1] == nj)
            return 1;
    return 0;
}

static int t_paridad_hex(void)
{
    /* Coordenadas del MAPA (fila, col); con relleno son (fila+1, col+1). */
    static const int par[6][2]   = {{1, 2}, {3, 2}, {1, 1}, {2, 1}, {1, 3}, {2, 3}};
    static const int impar[6][2] = {{1, 3}, {3, 3}, {2, 2}, {3, 2}, {2, 4}, {3, 4}};
    for (int k = 0; k < 6; k++) {
        CHECK(es_vecino(2 + 1, 2 + 1, par[k][0] + 1, par[k][1] + 1));
        CHECK(es_vecino(2 + 1, 3 + 1, impar[k][0] + 1, impar[k][1] + 1));
    }
    /* suma_vecinos suma exactamente esas 6 celdas */
    Grilla g;
    CHECK(grilla_crear(&g, 6, 6, 1) == 0);
    for (int k = 0; k < 6; k++)
        g.v[IDX(&g, impar[k][0] + 1, impar[k][1] + 1)] = 1.0 + k;
    g.v[IDX(&g, 2 + 1, 3 + 1)] = 100.0;   /* la celda misma no cuenta */
    CHECK(suma_vecinos(g.v, g.ancho, 3, 4) == 21.0);
    grilla_liberar(&g);
    return 1;
}

static int t_vecindad_simetrica(void)
{
    for (int i = 2; i <= 7; i++)
        for (int j = 2; j <= 7; j++) {
            const int (*t)[2] = vecinos_de(j);
            for (int k = 0; k < 6; k++) {
                int ni = i + t[k][0], nj = j + t[k][1];
                CHECK(!(ni == i && nj == j));
                CHECK(es_vecino(ni, nj, i, j));
            }
        }
    return 1;
}

/* ------------------------------------------------------------------- rng */

static int t_rng_reproducible(void)
{
    double a = uniforme(12345, 3, 1000, 7);
    CHECK(a == uniforme(12345, 3, 1000, 7));
    CHECK(a != uniforme(12346, 3, 1000, 7));
    CHECK(a != uniforme(12345, 4, 1000, 7));
    CHECK(a != uniforme(12345, 3, 1001, 7));
    CHECK(a != uniforme(12345, 3, 1000, 8));
    CHECK(uniforme(1, ANIO_INICIAL, 0, 0) != uniforme(1, 0, 0, 0));
    double suma = 0.0;
    const int n = 1000000;
    for (int k = 0; k < n; k++) {
        double u = uniforme(42, k % 10, k / 10, k % 7);
        CHECK(u >= 0.0 && u < 1.0);
        suma += u;
    }
    CHECK(fabs(suma / n - 0.5) < 0.002);
    return 1;
}

/* ------------------------------------------------------------ microescala */

static int t_grilla_vacia(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 10; p.cols = 10;
    Grilla g;
    CHECK(grilla_crear(&g, 10, 10, 1) == 0);
    for (int a = 0; a < 5; a++)
        microescala(&g, &p, a, 0, g.halo, g.halo + g.filas);
    size_t total = (size_t)(g.filas + 2 * g.halo) * g.ancho;
    for (size_t k = 0; k < total; k++)
        CHECK(g.v[k] == 0.0);
    grilla_liberar(&g);
    return 1;
}

static int t_equilibrio_logistico(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 1; p.cols = 1;
    Grilla g;
    CHECK(grilla_crear(&g, 1, 1, 1) == 0);
    g.v[IDX(&g, 1, 1)] = 0.1;
    for (int a = 0; a < 30; a++)
        microescala(&g, &p, a, 0, 1, 2);
    double pi = g.v[IDX(&g, 1, 1)];
    fprintf(stderr, "    pi tras 30 años = %.4f (esperado ~ 1 - d/b = 0.8)\n", pi);
    CHECK(pi >= 0.75 && pi <= 0.85);
    grilla_liberar(&g);
    return 1;
}

/* ---------------------------------------------- inclusión, reglas 2 y 3 */

typedef struct { Grilla P, I, E, S, Pn; } Buffers;

static int buffers_crear(Buffers *b, int filas, int cols, int halo)
{
    return grilla_crear(&b->P, filas, cols, halo) | grilla_crear(&b->I, filas, cols, halo) |
           grilla_crear(&b->E, filas, cols, halo) | grilla_crear(&b->S, filas, cols, halo) |
           grilla_crear(&b->Pn, filas, cols, halo);
}

static void buffers_liberar(Buffers *b)
{
    grilla_liberar(&b->P); grilla_liberar(&b->I); grilla_liberar(&b->E);
    grilla_liberar(&b->S); grilla_liberar(&b->Pn);
}

/* Dispersión de un año sobre la grilla secuencial (sin microescala). */
static void dispersion(Buffers *b, const Params *p, int anio)
{
    int h = b->P.halo, n = b->P.filas;
    inclusion(&b->P, &b->I, p, anio, 0, h - 1, h + n + 1);
    emision(&b->P, &b->I, &b->E, &b->S, p, 0, h, h + n);
    actualizacion(&b->P, &b->I, &b->E, &b->S, &b->Pn, p, anio, 0);
}

static double suma_mapa(const Grilla *g)
{
    double s = 0.0;
    for (int i = g->halo; i < g->halo + g->filas; i++)
        for (int j = 1; j <= g->cols; j++)
            s += g->v[IDX(g, i, j)];
    return s;
}

static int t_conservacion(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 20; p.cols = 20;
    p.inclusion = 0; p.gamma2 = 1.0; p.phi = 1.0; p.rho = 0.0;
    Buffers b;
    CHECK(buffers_crear(&b, 20, 20, 1) == 0);
    b.P.v[IDX(&b.P, 1 + 10, 1 + 10)] = 0.5;
    b.P.v[IDX(&b.P, 1 + 10, 1 + 11)] = 0.2;
    dispersion(&b, &p, 0);
    CHECK(fabs(suma_mapa(&b.Pn) - suma_mapa(&b.P)) < 1e-12);
    CHECK(b.Pn.v[IDX(&b.Pn, 1 + 9, 1 + 10)] > 0.0);     /* llegó a una vecina */
    buffers_liberar(&b);
    return 1;
}

static int t_emision_foco(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 9; p.cols = 9; p.inclusion = 0;
    Buffers b;
    CHECK(buffers_crear(&b, 9, 9, 1) == 0);
    size_t x = IDX(&b.P, 1 + 4, 1 + 4);
    b.P.v[x] = 0.7;
    dispersion(&b, &p, 0);
    CHECK(fabs(b.E.v[x] - 0.8 * (0.7 - 0.1)) < 1e-15);
    CHECK(fabs(b.S.v[x] - 0.8 * 0.48 / 7) < 1e-15);
    /* la celda emisora queda con P - E + S (recibe su propia parte) */
    CHECK(fabs(b.Pn.v[x] - (0.7 - 0.48 + 0.8 * 0.48 / 7)) < 1e-15);
    buffers_liberar(&b);
    return 1;
}

static int t_densidades_en_rango(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 15; p.cols = 15;
    Buffers b;
    CHECK(buffers_crear(&b, 15, 15, 2) == 0);
    for (int i = 0; i < 15; i++)
        for (int j = 0; j < 15; j++)
            b.P.v[IDX(&b.P, i + 2, j + 1)] = uniforme(7, ANIO_INICIAL, i * 15 + j, 0);
    for (int a = 0; a < 20; a++) {
        microescala(&b.P, &p, a, 0, 2, 17);
        dispersion(&b, &p, a);
        grilla_intercambiar(&b.P, &b.Pn);
        for (int i = 2; i < 17; i++)
            for (int j = 1; j <= 15; j++) {
                double v = b.P.v[IDX(&b.P, i, j)];
                CHECK(v >= 0.0 && v <= 1.0);
            }
    }
    buffers_liberar(&b);
    return 1;
}

static int t_inclusion_aislada(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 5; p.cols = 5;
    Grilla P, I;
    CHECK(grilla_crear(&P, 5, 5, 2) == 0 && grilla_crear(&I, 5, 5, 2) == 0);
    size_t x = IDX(&P, 2 + 2, 1 + 2);
    P.v[x] = 0.6;                       /* w = 1, dmax = 0.6 -> p_I = 0.3 */
    int incluidas = 0;
    const int n = 10000;
    for (int s = 0; s < n; s++) {
        p.semilla = (uint64_t)s;
        inclusion(&P, &I, &p, 0, 0, 1, 2 + 5 + 1);
        incluidas += I.v[x] == 1.0;
        CHECK(I.v[IDX(&I, 1, 1)] == 1.0);          /* fuera del mapa: siempre incluida */
        CHECK(I.v[IDX(&I, 2 + 2, 0)] == 1.0);      /* columna de relleno: incluida */
    }
    double f = (double)incluidas / n;
    fprintf(stderr, "    frecuencia de inclusión = %.4f (esperado 0.30)\n", f);
    CHECK(fabs(f - 0.30) < 0.02);
    grilla_liberar(&P); grilla_liberar(&I);
    return 1;
}

static const Test TESTS[] = {
    {"params_por_defecto_validos", "los valores de la Tabla 2 pasan la validación", t_params_por_defecto_validos},
    {"params_invalidos",        "phi+rho > 1, gamma fuera de [0,1] y N chico se rechazan", t_params_invalidos},
    {"grilla_crear_ceros",      "la grilla con halo se reserva en 0 con el ancho correcto", t_grilla_crear_ceros},
    {"paridad_hex",             "vecinos de columnas par e impar del mapa (impares bajadas media celda)", t_paridad_hex},
    {"vecindad_simetrica",      "si A es vecino de B, B es vecino de A", t_vecindad_simetrica},
    {"rng_reproducible",        "uniforme() da lo mismo con los mismos argumentos y cae en [0, 1)", t_rng_reproducible},
    {"grilla_vacia",            "sin escarabajos al inicio, no aparecen escarabajos", t_grilla_vacia},
    {"conservacion",            "sin pérdidas ni sorteos, la dispersión conserva la masa", t_conservacion},
    {"emision_foco",            "celda aislada 0.7: E = 0.48, S = 0.8*0.48/7", t_emision_foco},
    {"densidades_en_rango",     "todas las densidades quedan en [0, 1]", t_densidades_en_rango},
    {"inclusion_aislada",       "celda aislada 0.6: p_I = 0.3; auxiliares siempre incluidas", t_inclusion_aislada},
    {"equilibrio_logistico",    "sólo la microescala: una celda tiende a 1 - d/b = 0.8", t_equilibrio_logistico},
    {"openmp_igual_secuencial", "con 1 y con k hebras el resultado es idéntico", NULL},
    {"reparto_filas",           "el reparto BSP cubre todas las filas sin huecos ni solapes", NULL},
    {"bsp_igual_secuencial",    "con 2 y 3 procesadores (diseños A y B) se obtiene lo mismo", NULL},
};

int main(void)
{
    int n = (int)(sizeof TESTS / sizeof TESTS[0]);
    int pasan = 0, fallan = 0, pendientes = 0;
    for (int k = 0; k < n; k++) {
        if (TESTS[k].correr == NULL) {
            printf("SKIP  %-26s %s\n", TESTS[k].nombre, TESTS[k].que_verifica);
            pendientes++;
        } else if (TESTS[k].correr()) {
            printf("OK    %s\n", TESTS[k].nombre);
            pasan++;
        } else {
            printf("FALLA %s\n", TESTS[k].nombre);
            fallan++;
        }
        fflush(stdout);
    }
    printf("\n%d pasan, %d fallan, %d pendientes\n", pasan, fallan, pendientes);
    return fallan ? 1 : 0;
}
