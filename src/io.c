#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "io.h"

int crear_carpeta(const char *ruta)
{
    char buf[4096];
    size_t n = strlen(ruta);
    if (n == 0 || n >= sizeof buf)
        return -1;
    memcpy(buf, ruta, n + 1);
    for (size_t k = 1; k <= n; k++) {
        if (buf[k] == '/' || buf[k] == '\0') {
            char c = buf[k];
            buf[k] = '\0';
            if (mkdir(buf, 0755) != 0 && errno != EEXIST) {
                fprintf(stderr, "no se pudo crear la carpeta '%s'\n", buf);
                return -1;
            }
            buf[k] = c;
        }
    }
    return 0;
}

static FILE *abrir(const char *ruta)
{
    FILE *f = fopen(ruta, "w");
    if (!f)
        fprintf(stderr, "no se pudo escribir '%s'\n", ruta);
    return f;
}

int guardar_csv(const Grilla *G, const char *ruta)
{
    FILE *f = abrir(ruta);
    if (!f)
        return -1;
    for (int i = G->halo; i < G->halo + G->filas; i++)
        for (int j = 1; j <= G->cols; j++)
            fprintf(f, "%.17g%c", G->v[IDX(G, i, j)], j == G->cols ? '\n' : ',');
    return fclose(f) == 0 ? 0 : -1;
}

FILE *evolucion_abrir(const char *carpeta)
{
    char ruta[4200];
    if (crear_carpeta(carpeta) != 0)
        return NULL;
    snprintf(ruta, sizeof ruta, "%s/evolucion.csv", carpeta);
    FILE *f = abrir(ruta);
    if (f)
        fprintf(f, "anio,fila,col,densidad\n");
    return f;
}

void evolucion_anio(FILE *f, const Grilla *G, int anio)
{
    for (int i = 0; i < G->filas; i++)
        for (int j = 0; j < G->cols; j++) {
            double x = G->v[IDX(G, i + G->halo, j + 1)];
            if (x > 0.0)
                fprintf(f, "%d,%d,%d,%.17g\n", anio, i, j, x);
        }
}

int evolucion_cerrar(FILE *f)
{
    int mal = ferror(f);
    if (fclose(f) != 0 || mal) {
        fprintf(stderr, "no se pudo escribir evolucion.csv\n");
        return -1;
    }
    return 0;
}

int guardar_series(const Resultado *r, int anios, const char *ruta)
{
    FILE *f = abrir(ruta);
    if (!f)
        return -1;
    fprintf(f, "anio,poblacion,infestadas\n");
    for (int a = 0; a <= anios; a++)
        fprintf(f, "%d,%.17g,%d\n", a, r->poblacion[a], r->infestadas[a]);
    return fclose(f) == 0 ? 0 : -1;
}

int guardar_resumen(const Params *p, const Resultado *r, int hebras, int procesadores,
                    char diseno, const char *ruta,
                    void (*extra)(FILE *f, void *datos), void *datos)
{
    FILE *f = abrir(ruta);
    if (!f)
        return -1;
    fprintf(f, "{\n");
    fprintf(f, "  \"filas\": %d,\n  \"cols\": %d,\n  \"anios\": %d,\n", p->filas, p->cols, p->anios);
    fprintf(f, "  \"b\": %.17g,\n  \"d\": %.17g,\n  \"C\": %d,\n  \"N\": %d,\n  \"M\": %d,\n",
            p->b, p->d, p->C, p->N, p->M);
    fprintf(f, "  \"gamma1\": %.17g,\n  \"gamma2\": %.17g,\n  \"phi\": %.17g,\n  \"rho\": %.17g,\n",
            p->gamma1, p->gamma2, p->phi, p->rho);
    fprintf(f, "  \"semilla\": %llu,\n  \"inclusion\": %d,\n  \"supervivencia_paper\": %d,\n",
            (unsigned long long)p->semilla, p->inclusion, p->supervivencia_paper);
    fprintf(f, "  \"schedule\": \"%s\",\n", p->schedule_dinamico ? "dynamic" : "static");
    fprintf(f, "  \"hebras\": %d,\n  \"procesadores\": %d,\n  \"diseno\": \"%c\",\n",
            hebras, procesadores, diseno);
    fprintf(f, "  \"t_microescala\": %.9g,\n  \"t_emision\": %.9g,\n"
               "  \"t_actualizacion\": %.9g,\n  \"t_total\": %.9g",
            r->t_microescala, r->t_emision, r->t_actualizacion, r->t_total);
    if (extra)
        extra(f, datos);
    fprintf(f, "\n}\n");
    return fclose(f) == 0 ? 0 : -1;
}
