/*
 * medir_gl.c — mide los parámetros BSP G y L de esta máquina con BSPonMPI.
 *
 * Para cada h, cada procesador manda h doubles en un superpaso, de dos formas:
 *   "put":  bsp_put de UNA palabra cada vez, repartidas entre los demás
 *           (como bspbench de Bisseling, "Parallel Scientific Computation").
 *   "send": bsp_send de un solo mensaje de h/(p-1) doubles a cada uno de los
 *           demás: es lo que hacen los halos del simulador (filas enteras).
 * Se repite el superpaso NITER veces y se toma la mediana de BLOQUES bloques.
 * L = T(0) (superpaso vacío) y G = pendiente por mínimos cuadrados de
 * T(h) - L contra h (pasando por el origen): con el ruido de una máquina de
 * escritorio el intercepto libre puede salir negativo. Se informa R2 del ajuste.
 * También mide r (flops/s) con un DAXPY para expresar G y L en flops.
 *
 *   mpirun --bind-to none -np 4 ./build/medir_gl [carpeta_salida]
 * Escribe <carpeta>/gl_p<p>_put.csv, gl_p<p>_send.csv (h, t_s) y gl_p<p>.json.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <bsp.h>

#define HMAX 16384
#define PASO 512
#define NITER 100
#define BLOQUES 7
#define NH (HMAX / PASO + 1)

static int g_argc;
static double *g_dst;   /* área registrada para bsp_put */
static char **g_argv;

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* flops/s de un DAXPY sobre vectores de n doubles (en el procesador 0). */
static double medir_r(void)
{
    const int n = 1 << 16, rep = 2000;
    double *x = malloc(n * sizeof(double)), *y = malloc(n * sizeof(double));
    for (int i = 0; i < n; i++) {
        x[i] = 1.0 / (i + 1);
        y[i] = 0.5;
    }
    double a = 1.0 / 3, t0 = bsp_time();
    for (int k = 0; k < rep; k++) {
        for (int i = 0; i < n; i++)
            y[i] += a * x[i];
        a = -a;
    }
    double t = bsp_time() - t0;
    volatile double sumidero = y[n / 2];
    (void)sumidero;
    free(x);
    free(y);
    return 2.0 * n * rep / t;
}

typedef struct { double G, L, R2; } Ajuste;

/* Tiempo de un superpaso con h doubles enviados por procesador (mediana de bloques). */
static double superpaso(int h, int modo_send, const double *src)
{
    const int pid = bsp_pid(), np = bsp_nprocs();
    const int otros = np > 1 ? np - 1 : 1;
    double bloques[BLOQUES];
    for (int b = 0; b < BLOQUES; b++) {
        bsp_sync();
        double t0 = bsp_time();
        for (int it = 0; it < NITER; it++) {
            if (modo_send) {
                int resto = h, tag = 0;
                for (int k = 0; k < otros && resto > 0; k++) {
                    int dest = np == 1 ? 0 : (pid + 1 + k) % np;
                    int cuanto = h / otros + (k < h % otros);
                    bsp_send(dest, &tag, src, (bsp_size_t)(cuanto * sizeof(double)));
                    resto -= cuanto;
                }
            } else {
                for (int i = 0; i < h; i++) {
                    int dest = np == 1 ? 0 : (pid + 1 + i % (np - 1)) % np;
                    bsp_put(dest, &src[i], g_dst, (bsp_size_t)(i * sizeof(double)), sizeof(double));
                }
            }
            bsp_sync();
        }
        bloques[b] = (bsp_time() - t0) / NITER;
    }
    qsort(bloques, BLOQUES, sizeof(double), cmp_double);
    return bloques[BLOQUES / 2];
}

static Ajuste ajustar(const double *hs, const double *ts)
{
    Ajuste a;
    a.L = ts[0];
    double num = 0, den = 0;
    for (int k = 1; k < NH; k++) {
        num += hs[k] * (ts[k] - a.L);
        den += hs[k] * hs[k];
    }
    a.G = num / den;
    double media = 0, ss_tot = 0, ss_res = 0;
    for (int k = 0; k < NH; k++)
        media += ts[k] / NH;
    for (int k = 0; k < NH; k++) {
        double e = ts[k] - (a.G * hs[k] + a.L);
        ss_res += e * e;
        ss_tot += (ts[k] - media) * (ts[k] - media);
    }
    a.R2 = 1.0 - ss_res / ss_tot;
    return a;
}

static void guardar_csv(const char *salida, int np, const char *modo, const double *hs, const double *ts)
{
    char ruta[4200];
    snprintf(ruta, sizeof ruta, "%s/gl_p%d_%s.csv", salida, np, modo);
    FILE *f = fopen(ruta, "w");
    if (!f)
        return;
    fprintf(f, "h,t_s\n");
    for (int k = 0; k < NH; k++)
        fprintf(f, "%d,%.9g\n", (int)hs[k], ts[k]);
    fclose(f);
}

static void spmd(void)
{
    bsp_begin(bsp_nprocs());
    const int pid = bsp_pid(), np = bsp_nprocs();
    const char *salida = g_argc > 1 ? g_argv[1] : "resultados/benchmark";

    static double src[HMAX], dst[HMAX];
    for (int i = 0; i < HMAX; i++)
        src[i] = pid + i * 1e-6;
    bsp_size_t tagsize = sizeof(int);
    bsp_set_tagsize(&tagsize);
    bsp_push_reg(dst, sizeof dst);
    bsp_sync();
    g_dst = dst;

    double hs[NH], tput[NH], tsend[NH];
    for (int k = 0; k < NH; k++) {
        hs[k] = k * PASO;
        tput[k] = superpaso(k * PASO, 0, src);
        tsend[k] = superpaso(k * PASO, 1, src);
    }
    bsp_pop_reg(dst);
    bsp_sync();

    if (pid == 0) {
        Ajuste ap = ajustar(hs, tput), as = ajustar(hs, tsend);
        double r = medir_r();
        guardar_csv(salida, np, "put", hs, tput);
        guardar_csv(salida, np, "send", hs, tsend);
        char ruta[4200];
        snprintf(ruta, sizeof ruta, "%s/gl_p%d.json", salida, np);
        FILE *f = fopen(ruta, "w");
        if (f) {
            fprintf(f, "{\n  \"p\": %d,\n  \"r_flops\": %.9g,\n", np, r);
            fprintf(f, "  \"put\":  {\"G_s\": %.9g, \"L_s\": %.9g, \"G_flops\": %.6g, \"L_flops\": %.6g, \"R2\": %.6f},\n",
                    ap.G, ap.L, ap.G * r, ap.L * r, ap.R2);
            fprintf(f, "  \"send\": {\"G_s\": %.9g, \"L_s\": %.9g, \"G_flops\": %.6g, \"L_flops\": %.6g, \"R2\": %.6f}\n}\n",
                    as.G, as.L, as.G * r, as.L * r, as.R2);
            fclose(f);
        }
        printf("p=%d  r=%.2f Gflop/s\n", np, r / 1e9);
        printf("  put  (1 palabra): G=%.3e s/double (%.1f flops)  L=%.3e s (%.0f flops)  R2=%.4f\n",
               ap.G, ap.G * r, ap.L, ap.L * r, ap.R2);
        printf("  send (bloques):   G=%.3e s/double (%.1f flops)  L=%.3e s (%.0f flops)  R2=%.4f\n",
               as.G, as.G * r, as.L, as.L * r, as.R2);
    }
    bsp_end();
}

int main(int argc, char **argv)
{
    g_argc = argc;
    g_argv = argv;
    bsp_init(spmd, argc, argv);
    spmd();
    return 0;
}
