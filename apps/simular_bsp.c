/*
 * simular_bsp.c — simulación BSP + OpenMP con BSPlib (BSPonMPI).
 *
 * Todo en la misma máquina; p * hebras <= núcleos físicos:
 *   mpirun --bind-to none -np 4 ./build/simular_bsp --filas 256 --cols 256 --diseno A
 *   OMP_NUM_THREADS=2 mpirun --bind-to none -x OMP_NUM_THREADS -np 2 ./build/simular_bsp --diseno B
 *
 * Opciones: las de simular (ver cli.h) más --diseno A|B. El procesador 0
 * escribe final.csv, series.csv y resumen.json (con las métricas w, h y
 * espera en bsp_sync de cada procesador) e imprime t_total=<segundos>.
 *
 * Con --vivo simbolos|emoji el procesador 0 dibuja el mapa en la terminal al
 * final de cada año, con las franjas P0, P1... (más cómodo: scripts/vivo.sh).
 * Con --evolucion guarda además el mapa de cada año en evolucion.csv.
 */
#include <stdio.h>
#include <string.h>
#include <bsp.h>

#include "bsp_sim.h"
#include "cli.h"
#include "io.h"
#include "params.h"
#include "vista.h"

#ifdef _OPENMP
#include <omp.h>
#endif

#define MAX_PROCS 256

static int g_argc;
static char **g_argv;
static int g_rc = 0;

typedef struct {
    const MetricasBSP *m;
    int np;
} DatosMetricas;

static void escribir_metricas(FILE *f, void *datos)
{
    const DatosMetricas *d = datos;
    fprintf(f, ",\n  \"metricas\": [");
    for (int q = 0; q < d->np; q++)
        fprintf(f, "%s\n    {\"pid\": %d, \"filas\": %d, \"w\": %.9g, \"espera\": %.9g, "
                   "\"t_total\": %.9g, \"h\": %ld}",
                q ? "," : "", q, d->m[q].filas, d->m[q].w, d->m[q].espera, d->m[q].t_total,
                d->m[q].h);
    fprintf(f, "\n  ]");
}

/* Lo que hace pid 0 con el mapa al final de cada año (NULL: no se pidió). */
typedef struct {
    Vista *vista;
    FILE *evolucion;
} CadaAnio;

static void al_anio(const Grilla *P, int anio, const Resultado *r, void *ctx)
{
    CadaAnio *c = ctx;
    if (c->evolucion)
        evolucion_anio(c->evolucion, P, anio);
    if (c->vista)
        vista_cuadro(c->vista, P->v, (size_t)P->ancho, P->halo, 1, anio,
                     r->poblacion[anio], r->infestadas[anio]);
}

static void spmd(void)
{
    bsp_begin(bsp_nprocs());
    const int pid = bsp_pid(), np = bsp_nprocs();

    Params p = PARAMS_POR_DEFECTO;
    Opciones o = {.inicial = "centro", .salida = "resultados", .diseno = 'A'};
    int c = cli_leer(g_argc, g_argv, &p, &o, 1);    /* todos leen lo mismo */
    if (c != 0 || np > MAX_PROCS) {
        if (c == 1 && pid == 0)
            cli_ayuda(g_argv[0], 1);
        if (np > MAX_PROCS && pid == 0)
            fprintf(stderr, "a lo más %d procesadores\n", MAX_PROCS);
        g_rc = c == 1 ? 0 : 2;
        bsp_end();
        return;
    }

    int hebras = 1;
#ifdef _OPENMP
    hebras = omp_get_max_threads();
#endif
    static MetricasBSP m[MAX_PROCS];
    Grilla final0;
    Resultado r0;
    CadaAnio cada = {NULL, NULL};
    if (o.evolucion && pid == 0 && !(cada.evolucion = evolucion_abrir(o.salida))) {
        bsp_abort("no se pudo crear evolucion.csv\n");
        return;
    }
    Vista v;
    if (o.vivo && pid == 0
        && vista_iniciar(&v, o.vivo, o.pausa_ms, p.filas, p.cols, p.anios, np, hebras) != 0) {
        bsp_abort("sin memoria para la vista\n");
        return;
    }
    if (o.vivo && pid == 0)
        cada.vista = &v;
    int rc = simular_bsp_cada_anio(&p, o.diseno, o.inicial, &final0, &r0, m,
                                   o.vivo || o.evolucion ? al_anio : NULL, &cada);
    if (o.vivo && pid == 0)
        vista_terminar(&v, rc == 0 ? r0.t_total : -1.0);
    if (rc != 0) {
        g_rc = 1;
        bsp_end();
        return;
    }

    if (pid == 0) {
        DatosMetricas d = {m, np};
        char ruta[4200];
        int err = crear_carpeta(o.salida);
        if (cada.evolucion)
            err |= evolucion_cerrar(cada.evolucion);
        snprintf(ruta, sizeof ruta, "%s/final.csv", o.salida);
        err |= guardar_csv(&final0, ruta);
        snprintf(ruta, sizeof ruta, "%s/series.csv", o.salida);
        err |= guardar_series(&r0, p.anios, ruta);
        snprintf(ruta, sizeof ruta, "%s/resumen.json", o.salida);
        err |= guardar_resumen(&p, &r0, hebras, np, o.diseno, ruta, escribir_metricas, &d);
        if (!o.vivo)
            printf("t_total=%.6f\n", r0.t_total);
        for (int q = 0; q < np; q++)
            printf("  pid %d: filas=%d w=%.4f s, espera=%.4f s, h=%ld doubles\n",
                   q, m[q].filas, m[q].w, m[q].espera, m[q].h);
        grilla_liberar(&final0);
        resultado_liberar(&r0);
        g_rc = err ? 1 : 0;
    }
    bsp_end();
}

int main(int argc, char **argv)
{
    g_argc = argc;
    g_argv = argv;
    bsp_init(spmd, argc, argv);
    spmd();
    return g_rc;
}
