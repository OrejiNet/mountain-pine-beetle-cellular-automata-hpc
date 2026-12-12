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

static const Test TESTS[] = {
    {"params_por_defecto_validos", "los valores de la Tabla 2 pasan la validación", t_params_por_defecto_validos},
    {"params_invalidos",        "phi+rho > 1, gamma fuera de [0,1] y N chico se rechazan", t_params_invalidos},
    {"grilla_crear_ceros",      "la grilla con halo se reserva en 0 con el ancho correcto", t_grilla_crear_ceros},
    {"vecindad_simetrica",      "si A es vecino de B, B es vecino de A", NULL},
    {"rng_reproducible",        "uniforme() da lo mismo con los mismos argumentos y cae en [0, 1)", NULL},
    {"grilla_vacia",            "sin escarabajos al inicio, no aparecen escarabajos", NULL},
    {"densidades_en_rango",     "todas las densidades quedan en [0, 1]", NULL},
    {"equilibrio_logistico",    "con gamma1 = 0, una celda tiende a 1 - d/b = 0.8", NULL},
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
