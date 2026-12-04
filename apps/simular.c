/*
 * simular.c — simulación en un procesador: secuencial u OpenMP.
 *
 * Uso previsto:
 *   ./build/simular --filas 50 --cols 50 --anios 60 --inicial centro
 *   OMP_NUM_THREADS=4 ./build/simular --filas 800 --cols 800 --inicial uniforme
 *
 * Opciones previstas:
 *   --filas N --cols N --anios N --semilla N
 *   --gamma1 X --gamma2 X                 (el resto de Params con sus valores del paper)
 *   --inicial centro|aleatorio|uniforme|ruta.csv
 *   --salida carpeta                      (por defecto resultados/)
 * Las hebras se fijan con la variable de entorno OMP_NUM_THREADS.
 */
#include <stdio.h>
#include <string.h>

#include "params.h"
#include "grilla.h"
#include "inicial.h"
#include "simulacion.h"
#include "io.h"
#include "pendiente.h"

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        puts("Uso: simular [--filas N] [--cols N] [--anios N] [--semilla N]\n"
             "              [--inicial centro|aleatorio|uniforme|mapa.csv] [--salida carpeta]\n"
             "Hebras: OMP_NUM_THREADS=k ./build/simular ...");
        return 0;
    }

    Params p = PARAMS_POR_DEFECTO;
    (void)p;

    /* TODO:
     *   1. leer argumentos y sobrescribir p; params_validar(&p)
     *   2. grilla_crear + condición inicial
     *   3. simular(&p, &P, &r)
     *   4. guardar_csv, guardar_series, guardar_resumen en la carpeta de salida
     */
    PENDIENTE("main de simular");
}
