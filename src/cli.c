#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"
#include "vista.h"

void cli_ayuda(const char *programa, int acepta_diseno)
{
    printf("Uso: %s [--filas N] [--cols N] [--anios N] [--semilla N]\n"
           "       [--gamma1 X] [--gamma2 X] [--phi X] [--rho X] [--inicial centro|aleatorio|uniforme|mancha|mapa.csv]\n"
           "       [--salida carpeta] [--sin-inclusion] [--supervivencia paper|nuevas]\n"
           "       [--schedule static|dynamic]%s\n"
           "       [--vivo simbolos|emoji] [--pausa-ms N]   (animación del mapa en la terminal)\n"
           "       [--evolucion]   (guarda el mapa de cada año en <salida>/evolucion.csv)\n"
           "Hebras OpenMP: variable de entorno OMP_NUM_THREADS.\n",
           programa, acepta_diseno ? " [--diseno A|B]" : "");
}

static int entero(const char *s, long min, long max, long *out)
{
    char *fin;
    errno = 0;
    long v = strtol(s, &fin, 10);
    if (*s == '\0' || *fin != '\0' || errno == ERANGE || v < min || v > max)
        return -1;
    *out = v;
    return 0;
}

static int real(const char *s, double *out)
{
    char *fin;
    double v = strtod(s, &fin);
    if (*s == '\0' || *fin != '\0')
        return -1;
    *out = v;
    return 0;
}

int cli_leer(int argc, char **argv, Params *p, Opciones *o, int acepta_diseno)
{
    for (int k = 1; k < argc; k++) {
        const char *a = argv[k];
        const char *v = k + 1 < argc ? argv[k + 1] : NULL;
        long n;
        double x;
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0)
            return 1;
        if (strcmp(a, "--sin-inclusion") == 0) {
            p->inclusion = 0;
            continue;
        }
        if (strcmp(a, "--evolucion") == 0) {
            o->evolucion = 1;
            continue;
        }
        if (!v) {
            fprintf(stderr, "falta el valor de %s\n", a);
            return -1;
        }
        k++;
        if (strcmp(a, "--filas") == 0 && entero(v, 1, INT_MAX - 1, &n) == 0)         p->filas = (int)n;
        else if (strcmp(a, "--cols") == 0 && entero(v, 1, INT_MAX - 2, &n) == 0)     p->cols = (int)n;
        else if (strcmp(a, "--anios") == 0 && entero(v, 1, INT_MAX - 1, &n) == 0)    p->anios = (int)n;
        else if (strcmp(a, "--semilla") == 0 && entero(v, 0, LONG_MAX, &n) == 0)  p->semilla = (uint64_t)n;
        else if (strcmp(a, "--gamma1") == 0 && real(v, &x) == 0)        p->gamma1 = x;
        else if (strcmp(a, "--gamma2") == 0 && real(v, &x) == 0)        p->gamma2 = x;
        else if (strcmp(a, "--phi") == 0 && real(v, &x) == 0)           p->phi = x;
        else if (strcmp(a, "--rho") == 0 && real(v, &x) == 0)           p->rho = x;
        else if (strcmp(a, "--inicial") == 0)                           o->inicial = v;
        else if (strcmp(a, "--salida") == 0)                            o->salida = v;
        else if (strcmp(a, "--supervivencia") == 0 && strcmp(v, "paper") == 0)  p->supervivencia_paper = 1;
        else if (strcmp(a, "--supervivencia") == 0 && strcmp(v, "nuevas") == 0) p->supervivencia_paper = 0;
        else if (strcmp(a, "--schedule") == 0 && strcmp(v, "static") == 0)      p->schedule_dinamico = 0;
        else if (strcmp(a, "--schedule") == 0 && strcmp(v, "dynamic") == 0)     p->schedule_dinamico = 1;
        else if (strcmp(a, "--vivo") == 0 && strcmp(v, "simbolos") == 0)       o->vivo = VISTA_SIMBOLOS;
        else if (strcmp(a, "--vivo") == 0 && strcmp(v, "emoji") == 0)          o->vivo = VISTA_EMOJI;
        else if (strcmp(a, "--pausa-ms") == 0 && entero(v, 1, INT_MAX, &n) == 0)       o->pausa_ms = (int)n;
        else if (acepta_diseno && strcmp(a, "--diseno") == 0 && (strcmp(v, "A") == 0 || strcmp(v, "B") == 0))
            o->diseno = v[0];
        else {
            fprintf(stderr, "opción o valor inválido: %s %s (ver --help)\n", a, v);
            return -1;
        }
    }
    return params_validar(p) ? -1 : 0;
}
