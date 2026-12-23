/*
 * cli.h — opciones de línea de comandos comunes a simular y simular_bsp.
 *
 *   --filas N --cols N --anios N --semilla N --gamma1 X --gamma2 X
 *   --phi X --rho X
 *   --inicial centro|aleatorio|uniforme|mancha|mapa.csv   (por defecto centro)
 *   --salida carpeta                                 (por defecto resultados)
 *   --sin-inclusion  --supervivencia paper|nuevas  --schedule static|dynamic
 *   --diseno A|B                                     (sólo simular_bsp)
 *   --vivo simbolos|emoji  --pausa-ms N              (animación en la terminal)
 *   --evolucion                                      (guarda el mapa de cada año)
 */
#ifndef MPB_CLI_H
#define MPB_CLI_H

#include "params.h"

typedef struct {
    const char *inicial;
    const char *salida;
    char diseno;            /* 'A' o 'B' */
    int vivo;               /* 0: sin animación; VISTA_SIMBOLOS o VISTA_EMOJI (vista.h) */
    int pausa_ms;           /* pausa entre cuadros de la animación (0 = por defecto, 100 ms) */
    int evolucion;          /* 1: escribir <salida>/evolucion.csv (io.h) */
} Opciones;

/* Lee argv sobre p y o (que traen los valores por defecto). 0 si está bien,
 * 1 si se pidió --help, -1 si hay un error (ya impreso). acepta_diseno = 0
 * rechaza --diseno. */
int cli_leer(int argc, char **argv, Params *p, Opciones *o, int acepta_diseno);

/* Texto de ayuda. */
void cli_ayuda(const char *programa, int acepta_diseno);

#endif
