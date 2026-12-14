/*
 * cli.h — opciones de línea de comandos comunes a simular y simular_bsp.
 *
 *   --filas N --cols N --anios N --semilla N --gamma1 X --gamma2 X
 *   --inicial centro|aleatorio|uniforme|mapa.csv     (por defecto centro)
 *   --salida carpeta                                 (por defecto resultados)
 *   --sin-inclusion  --supervivencia paper|nuevas  --schedule static|dynamic
 *   --diseno A|B                                     (sólo simular_bsp)
 */
#ifndef MPB_CLI_H
#define MPB_CLI_H

#include "params.h"

typedef struct {
    const char *inicial;
    const char *salida;
    char diseno;            /* 'A' o 'B' */
} Opciones;

/* Lee argv sobre p y o (que traen los valores por defecto). 0 si está bien,
 * 1 si se pidió --help, -1 si hay un error (ya impreso). acepta_diseno = 0
 * rechaza --diseno. */
int cli_leer(int argc, char **argv, Params *p, Opciones *o, int acepta_diseno);

/* Texto de ayuda. */
void cli_ayuda(const char *programa, int acepta_diseno);

#endif
