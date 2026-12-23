#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "inicial.h"
#include "rng.h"

#define NUM_FOCOS 5

/* Escribe v en la celda global (fg, c) si es una fila propia. */
static void poner(Grilla *G, int fila_global0, int fg, int c, double v)
{
    int k = fg - fila_global0;
    if (k >= 0 && k < G->filas)
        G->v[IDX(G, k + G->halo, c + 1)] = v;
}

static int desde_csv(Grilla *G, const Params *p, const char *ruta, int fila_global0)
{
    FILE *f = fopen(ruta, "r");
    if (!f) {
        fprintf(stderr, "inicial: no se pudo abrir '%s' (ni es centro|aleatorio|uniforme|mancha)\n", ruta);
        return -1;
    }
    size_t cap = (size_t)p->cols * 32 + 1024;
    char *linea = malloc(cap);
    if (!linea) {
        fprintf(stderr, "inicial: sin memoria\n");
        fclose(f);
        return -1;
    }
    int fg = 0, err = 0;
    while (!err && fgets(linea, (int)cap, f)) {
        if (strspn(linea, " \t\r\n") == strlen(linea))
            continue;                               /* línea en blanco */
        if (fg >= p->filas) {
            fprintf(stderr, "inicial: '%s' tiene más de %d filas\n", ruta, p->filas);
            err = 1;
            break;
        }
        char *s = linea, *fin;
        int c = 0;
        for (;;) {
            double v = strtod(s, &fin);
            if (fin == s)
                break;
            if (!(v >= 0.0 && v <= 1.0)) {
                fprintf(stderr, "inicial: valor %g fuera de [0, 1] en la fila %d de '%s'\n",
                        v, fg + 1, ruta);
                err = 1;
                break;
            }
            if (c < p->cols)
                poner(G, fila_global0, fg, c, v);
            c++;
            s = fin + strspn(fin, " \t,;");
        }
        if (!err && c != p->cols) {
            fprintf(stderr, "inicial: la fila %d de '%s' tiene %d valores, se esperaban %d\n",
                    fg + 1, ruta, c, p->cols);
            err = 1;
        }
        fg++;
    }
    if (!err && fg != p->filas) {
        fprintf(stderr, "inicial: '%s' tiene %d filas, se esperaban %d\n", ruta, fg, p->filas);
        err = 1;
    }
    free(linea);
    fclose(f);
    return err ? -1 : 0;
}

int inicial_aplicar(Grilla *G, const Params *p, const char *tipo, int fila_global0)
{
    if (strcmp(tipo, "centro") == 0) {
        poner(G, fila_global0, p->filas / 2, p->cols / 2, 1.0);
    } else if (strcmp(tipo, "aleatorio") == 0) {
        int64_t total = (int64_t)p->filas * p->cols;
        for (int f = 0; f < NUM_FOCOS; f++) {
            int64_t celda = (int64_t)(uniforme(p->semilla, ANIO_INICIAL, f, 1) * total);
            poner(G, fila_global0, (int)(celda / p->cols), (int)(celda % p->cols), 1.0);
        }
    } else if (strcmp(tipo, "mancha") == 0) {
        /* disco centrado en (filas/2, cols/2) de radio filas/6: carga concentrada */
        double r = p->filas / 6.0, ci = p->filas / 2, cc = p->cols / 2;
        for (int k = 0; k < G->filas; k++) {
            int fg = fila_global0 + k;
            for (int c = 0; c < p->cols; c++) {
                double di = fg - ci, dc = c - cc;
                if (di * di + dc * dc <= r * r) {
                    int64_t celda = (int64_t)fg * p->cols + c;
                    G->v[IDX(G, k + G->halo, c + 1)] =
                        0.2 + 0.6 * uniforme(p->semilla, ANIO_INICIAL, celda, 0);
                }
            }
        }
    } else if (strcmp(tipo, "uniforme") == 0) {
        for (int k = 0; k < G->filas; k++) {
            int fg = fila_global0 + k;
            for (int c = 0; c < p->cols; c++) {
                int64_t celda = (int64_t)fg * p->cols + c;
                G->v[IDX(G, k + G->halo, c + 1)] =
                    0.2 + 0.6 * uniforme(p->semilla, ANIO_INICIAL, celda, 0);
            }
        }
    } else {
        return desde_csv(G, p, tipo, fila_global0);
    }
    return 0;
}
