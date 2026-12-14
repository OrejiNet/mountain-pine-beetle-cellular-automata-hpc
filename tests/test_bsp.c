/*
 * test_bsp.c — tests de la versión BSP. Correr con:  make test-bsp
 * (mpirun con 1, 2 y 3 procesadores). El procesador 0 corre además la
 * versión secuencial y compara bit a bit.
 */
#include <stdio.h>
#include <string.h>
#include <bsp.h>

#include "bsp_sim.h"
#include "inicial.h"
#include "params.h"
#include "simulacion.h"

static int g_fallas = 0;

#define CHECK(cond)                                                             \
    do {                                                                        \
        if (!(cond)) {                                                          \
            fprintf(stderr, "    falla: %s (%s:%d)\n", #cond, __FILE__, __LINE__); \
            return 0;                                                           \
        }                                                                       \
    } while (0)

static void informar(const char *nombre, int ok)
{
    if (bsp_pid() != 0)
        return;
    printf("%s %s (p=%d)\n", ok ? "OK   " : "FALLA", nombre, bsp_nprocs());
    fflush(stdout);
    if (!ok)
        g_fallas++;
}

/* Sólo en pid 0: el reparto cubre todas las filas sin huecos ni solapes. */
static int t_reparto_cubre(void)
{
    static const int filas[] = {1, 7, 50, 512};
    for (int a = 0; a < 4; a++)
        for (int np = 1; np <= 4; np++) {
            int esperado = 0, minimo = 1 << 30, maximo = 0;
            for (int pid = 0; pid < np; pid++) {
                int ini, fin;
                reparto_filas(filas[a], np, pid, &ini, &fin);
                CHECK(ini == esperado);
                CHECK(fin >= ini);
                esperado = fin;
                if (fin - ini < minimo) minimo = fin - ini;
                if (fin - ini > maximo) maximo = fin - ini;
            }
            CHECK(esperado == filas[a]);
            CHECK(maximo - minimo <= 1);
        }
    return 1;
}

/* Todos los procesadores: corre BSP y, en pid 0, compara con el secuencial. */
static int igual_secuencial(const Params *p, char diseno, const char *inicial)
{
    Grilla final0;
    Resultado r0;
    MetricasBSP m[16];
    int rc = simular_bsp(p, diseno, inicial, &final0, &r0, m);
    if (bsp_pid() != 0)
        return rc == 0;
    CHECK(rc == 0);

    Grilla S;
    Resultado rs;
    CHECK(grilla_crear(&S, p->filas, p->cols, halo_necesario(p, 'S')) == 0);
    CHECK(inicial_aplicar(&S, p, inicial, 0) == 0);
    CHECK(simular(p, &S, &rs) == 0);
    for (int k = 0; k < p->filas; k++)
        CHECK(memcmp(&S.v[IDX(&S, k + S.halo, 1)], &final0.v[IDX(&final0, k + final0.halo, 1)],
                     (size_t)p->cols * sizeof(double)) == 0);
    CHECK(memcmp(rs.poblacion, r0.poblacion, (size_t)(p->anios + 1) * sizeof(double)) == 0);
    CHECK(memcmp(rs.infestadas, r0.infestadas, (size_t)(p->anios + 1) * sizeof(int)) == 0);
    CHECK(rs.infestadas[p->anios] > 0);
    grilla_liberar(&S);
    grilla_liberar(&final0);
    resultado_liberar(&rs);
    resultado_liberar(&r0);
    return 1;
}

/* Muy pocas filas por procesador para el halo del diseño B: todos devuelven -1. */
static int t_B_pocas_filas(void)
{
    Params p = PARAMS_POR_DEFECTO;
    p.filas = bsp_nprocs() * halo_necesario(&p, 'B') - 1;
    p.cols = 10; p.anios = 2;
    Grilla f;
    Resultado r;
    MetricasBSP m[16];
    CHECK(simular_bsp(&p, 'B', "uniforme", &f, &r, m) == -1);
    return 1;
}

static void spmd(void)
{
    bsp_begin(bsp_nprocs());
    Params p = PARAMS_POR_DEFECTO;
    p.filas = 50; p.cols = 40; p.anios = 10;

    if (bsp_pid() == 0)
        informar("reparto_cubre", t_reparto_cubre());

    informar("bsp_A_igual_secuencial", igual_secuencial(&p, 'A', "uniforme"));
    p.inclusion = 0;
    informar("bsp_A_sin_inclusion", igual_secuencial(&p, 'A', "uniforme"));
    p.inclusion = 1;
    informar("bsp_A_foco_central", igual_secuencial(&p, 'A', "centro"));

    informar("bsp_B_igual_secuencial", igual_secuencial(&p, 'B', "uniforme"));
    p.inclusion = 0;
    informar("bsp_B_sin_inclusion", igual_secuencial(&p, 'B', "uniforme"));
    p.inclusion = 1;
    informar("bsp_B_foco_central", igual_secuencial(&p, 'B', "centro"));
    informar("bsp_B_pocas_filas", t_B_pocas_filas());

    bsp_end();
}

int main(int argc, char **argv)
{
    bsp_init(spmd, argc, argv);
    spmd();
    return g_fallas ? 1 : 0;
}
