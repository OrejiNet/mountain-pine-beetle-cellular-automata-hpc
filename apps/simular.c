/*
 * simular.c — simulación en un procesador: secuencial u OpenMP.
 *
 *   ./build/simular --filas 50 --cols 50 --anios 60 --inicial centro
 *   OMP_NUM_THREADS=4 ./build/simular --filas 512 --cols 512 --inicial uniforme
 *
 * Opciones: ver cli.h o --help. Escribe final.csv, series.csv y resumen.json
 * en la carpeta de salida e imprime t_total=<segundos>.
 *
 * Con --vivo simbolos|emoji dibuja el mapa en la terminal al final de cada año:
 *   OMP_NUM_THREADS=8 ./build/simular --filas 60 --cols 60 --anios 200 --vivo simbolos
 * Con --evolucion guarda además el mapa de cada año en evolucion.csv.
 */
#include <stdio.h>

#include "cli.h"
#include "grilla.h"
#include "inicial.h"
#include "io.h"
#include "params.h"
#include "simulacion.h"
#include "vista.h"

#ifdef _OPENMP
#include <omp.h>
#endif

/* Lo que se hace con el mapa al final de cada año (NULL: no se pidió). */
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

    int hebras = 1;
#ifdef _OPENMP
    hebras = omp_get_max_threads();
#endif
    CadaAnio cada = {NULL, NULL};
    if (o.evolucion && !(cada.evolucion = evolucion_abrir(o.salida)))
        return 1;
    Vista v;
    if (o.vivo && vista_iniciar(&v, o.vivo, o.pausa_ms, p.filas, p.cols, p.anios, 1, hebras) != 0) {
        fprintf(stderr, "sin memoria para la vista\n");
        return 1;
    }
    v.sin_franjas = p.schedule_dinamico;
    if (o.vivo)
        cada.vista = &v;
    if (simular_cada_anio(&p, &P, &r, o.vivo || o.evolucion ? al_anio : NULL, &cada) != 0) {
        if (o.vivo)
            vista_terminar(&v, -1.0);
        fprintf(stderr, "sin memoria durante la simulación\n");
        return 1;
    }
    if (o.vivo)
        vista_terminar(&v, r.t_total);
    char ruta[4200];
    int err = crear_carpeta(o.salida);
    if (cada.evolucion)
        err |= evolucion_cerrar(cada.evolucion);
    snprintf(ruta, sizeof ruta, "%s/final.csv", o.salida);
    err |= guardar_csv(&P, ruta);
    snprintf(ruta, sizeof ruta, "%s/series.csv", o.salida);
    err |= guardar_series(&r, p.anios, ruta);
    snprintf(ruta, sizeof ruta, "%s/resumen.json", o.salida);
    err |= guardar_resumen(&p, &r, hebras, 1, 'S', ruta, NULL, NULL);
    if (!o.vivo)
        printf("t_total=%.6f\n", r.t_total);

    grilla_liberar(&P);
    resultado_liberar(&r);
    return err ? 1 : 0;
}
