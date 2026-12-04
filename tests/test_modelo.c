/*
 * test_modelo.c — tests planificados. Correr con:  make test
 *
 * Cada test empieza como SKIP. Al implementar la función que prueba,
 * cambien su entrada a una función que devuelva 1 (pasa) o 0 (falla).
 */
#include <stdio.h>

typedef struct {
    const char *nombre;
    const char *que_verifica;
    int (*correr)(void);        /* NULL = todavía no implementado (SKIP) */
} Test;

static const Test TESTS[] = {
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
            printf("SKIP  %-24s %s\n", TESTS[k].nombre, TESTS[k].que_verifica);
            pendientes++;
        } else if (TESTS[k].correr()) {
            printf("OK    %s\n", TESTS[k].nombre);
            pasan++;
        } else {
            printf("FALLA %s\n", TESTS[k].nombre);
            fallan++;
        }
    }
    printf("\n%d pasan, %d fallan, %d pendientes\n", pasan, fallan, pendientes);
    return fallan ? 1 : 0;
}
