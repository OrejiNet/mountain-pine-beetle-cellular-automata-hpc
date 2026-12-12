/*
 * simular.c — simulación en un procesador: secuencial u OpenMP.
 *
 *   ./build/simular --filas 50 --cols 50 --anios 60 --inicial centro
 *   OMP_NUM_THREADS=4 ./build/simular --filas 512 --cols 512 --inicial uniforme
 *
 * Opciones: ver cli.h o --help. Escribe final.csv, series.csv y resumen.json
 * en la carpeta de salida e imprime t_total=<segundos>.
 */
#include <stdio.h>

#include "cli.h"
#include "grilla.h"
#include "inicial.h"
#include "io.h"
#include "params.h"
#include "simulacion.h"

#ifdef _OPENMP
#include <omp.h>
#endif

int main(int argc, char **argv)
{
    Params p = PARAMS_POR_DEFECTO;
    Opciones o = {.inicial = "centro", .salida = "resultados", .diseno = 'S'};
    int c = cli_leer(argc, argv, &p, &o, 0);
    if (c == 1) {
        cli_ayuda(argv[0], 0);
        return 0;
    }
    if (c != 0)
        return 2;

    Grilla P;
    Resultado r;
    if (grilla_crear(&P, p.filas, p.cols, halo_necesario(&p, 'S')) != 0) {
        fprintf(stderr, "sin memoria para la grilla\n");
        return 1;
    }
    if (inicial_aplicar(&P, &p, o.inicial, 0) != 0)
        return 1;
    if (simular(&p, &P, &r) != 0) {
        fprintf(stderr, "sin memoria durante la simulación\n");
        return 1;
    }

    int hebras = 1;
#ifdef _OPENMP
    hebras = omp_get_max_threads();
#endif
    char ruta[4200];
    int err = crear_carpeta(o.salida);
    snprintf(ruta, sizeof ruta, "%s/final.csv", o.salida);
    err |= guardar_csv(&P, ruta);
    snprintf(ruta, sizeof ruta, "%s/series.csv", o.salida);
    err |= guardar_series(&r, p.anios, ruta);
    snprintf(ruta, sizeof ruta, "%s/resumen.json", o.salida);
    err |= guardar_resumen(&p, &r, hebras, 1, 'S', ruta, NULL, NULL);
    printf("t_total=%.6f\n", r.t_total);

    grilla_liberar(&P);
    resultado_liberar(&r);
    return err ? 1 : 0;
}
