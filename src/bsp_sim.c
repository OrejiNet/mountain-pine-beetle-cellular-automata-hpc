#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <bsp.h>

#include "bsp_sim.h"
#include "inicial.h"
#include "reglas.h"

/* Tags de los mensajes: {tipo, valor}. */
enum { TAG_HALO = 0, TAG_FILA = 1, TAG_POB = 2, TAG_INF = 3, TAG_METRICAS = 4,
       TAG_VISTA = 5 };
/* Para halos: valor = id_grilla * 2 + lado (0 = viene de arriba, 1 = viene de abajo). */

void reparto_filas(int filas, int nprocs, int pid, int *inicio, int *fin)
{
    int base = filas / nprocs, resto = filas % nprocs;
    *inicio = pid * base + (pid < resto ? pid : resto);
    *fin = *inicio + base + (pid < resto ? 1 : 0);
}

long enviar_halos(const Grilla *A, int nfilas, int id)
{
    const int pid = bsp_pid(), np = bsp_nprocs();
    const bsp_size_t bytes = (bsp_size_t)((size_t)nfilas * A->ancho * sizeof(double));
    long enviados = 0;
    if (pid > 0) {          /* mis primeras filas: al de arriba, que las recibe "desde abajo" */
        int tag[2] = {TAG_HALO, id * 2 + 1};
        bsp_send(pid - 1, tag, &A->v[IDX(A, A->halo, 0)], bytes);
        enviados += (long)nfilas * A->cols;
    }
    if (pid < np - 1) {     /* mis últimas filas: al de abajo, que las recibe "desde arriba" */
        int tag[2] = {TAG_HALO, id * 2 + 0};
        bsp_send(pid + 1, tag, &A->v[IDX(A, A->halo + A->filas - nfilas, 0)], bytes);
        enviados += (long)nfilas * A->cols;
    }
    return enviados;
}

void leer_halos(Grilla *const *grillas, int ngrillas, int nfilas)
{
    bsp_nprocs_t nmsg;
    bsp_size_t total;
    bsp_qsize(&nmsg, &total);
    for (int k = 0; k < nmsg; k++) {
        bsp_size_t bytes;
        int tag[2];
        bsp_get_tag(&bytes, tag);
        int id = tag[1] / 2, lado = tag[1] % 2;
        if (tag[0] != TAG_HALO || id < 0 || id >= ngrillas) {
            bsp_abort("leer_halos: mensaje inesperado {%d, %d}\n", tag[0], tag[1]);
            return;
        }
        Grilla *g = grillas[id];
        int fila0 = lado == 0 ? g->halo - nfilas : g->halo + g->filas;
        bsp_move(&g->v[IDX(g, fila0, 0)], bytes);
    }
}

/* Estado local de un procesador. */
typedef struct {
    const Params *p;
    int pid, np, ini, n, h;
    Grilla P, I, E, S, Pn;
    double *pob;        /* (anios+1) x n: población por fila propia y año */
    int *inf;
    MetricasBSP m;
    double t_micro, t_disp, t_act;
    AlAnio al_anio;     /* vista en vivo, o NULL */
    void *ctx;
    Grilla mapa;        /* pid 0: mapa completo del año (sólo con al_anio) */
    Resultado serie;    /* pid 0: población e infestadas hasta el año (sólo con al_anio) */
    double t_vista;     /* segundos en mostrar(), que no se cuentan en t_total */
} Local;

static double t_sync(Local *L)
{
    double t = bsp_time();
    bsp_sync();
    double dt = bsp_time() - t;
    L->m.espera += dt;
    return dt;
}

static void registrar(Local *L, int anio)
{
    estadisticas_filas(&L->P, &L->pob[(size_t)anio * L->n], &L->inf[(size_t)anio * L->n]);
}

/* Un año con el diseño A: 2 superpasos. */
static void anio_A(Local *L, int a)
{
    const Params *p = L->p;
    const int h = L->h, n = L->n;
    double t0 = bsp_time();
    microescala(&L->P, p, a, L->ini, h, h + n);
    double t1 = bsp_time();
    L->m.h += enviar_halos(&L->P, h, 0);
    L->t_micro += t1 - t0;
    L->m.w += bsp_time() - t0;
    t_sync(L);
    Grilla *gp[1] = {&L->P};
    leer_halos(gp, 1, h);

    t0 = bsp_time();
    inclusion(&L->P, &L->I, p, a, L->ini, h - 1, h + n + 1);
    emision(&L->P, &L->I, &L->E, &L->S, p, L->ini, h, h + n);
    L->m.h += enviar_halos(&L->S, 1, 0);
    t1 = bsp_time();
    L->t_disp += t1 - t0;
    L->m.w += t1 - t0;
    t_sync(L);
    Grilla *gs[1] = {&L->S};
    leer_halos(gs, 1, 1);

    t0 = bsp_time();
    actualizacion(&L->P, &L->I, &L->E, &L->S, &L->Pn, p, a, L->ini);
    grilla_intercambiar(&L->P, &L->Pn);
    registrar(L, a + 1);
    t1 = bsp_time();
    L->t_act += t1 - t0;
    L->m.w += t1 - t0;
}

/* Un año con el diseño B: 1 superpaso; se recalculan las filas de halo. */
static void anio_B(Local *L, int a)
{
    const Params *p = L->p;
    const int h = L->h, n = L->n, total = n + 2 * h;
    double t0 = bsp_time();
    L->m.h += enviar_halos(&L->P, h, 0);
    L->m.w += bsp_time() - t0;
    t_sync(L);
    Grilla *gp[1] = {&L->P};
    leer_halos(gp, 1, h);

    t0 = bsp_time();
    microescala(&L->P, p, a, L->ini, 0, total);
    double t1 = bsp_time();
    /* La emisión en [h-1, h+n+1) lee I una fila más afuera: [h-2, h+n+2).
     * Con inclusión (h = 3) eso lee P hasta la fila 0; sin ella (h = 2) I = 1 sin leer P. */
    inclusion(&L->P, &L->I, p, a, L->ini, h - 2, h + n + 2);
    emision(&L->P, &L->I, &L->E, &L->S, p, L->ini, h - 1, h + n + 1);
    double t2 = bsp_time();
    actualizacion(&L->P, &L->I, &L->E, &L->S, &L->Pn, p, a, L->ini);
    grilla_intercambiar(&L->P, &L->Pn);
    registrar(L, a + 1);
    double t3 = bsp_time();
    L->t_micro += t1 - t0;
    L->t_disp += t2 - t1;
    L->t_act += t3 - t2;
    L->m.w += t3 - t0;
}

/* Todos mandan a pid 0 sus filas finales, sus estadísticas por fila y sus métricas. */
static void juntar(Local *L)
{
    const Params *p = L->p;
    for (int k = 0; k < L->n; k++) {
        int tag[2] = {TAG_FILA, L->ini + k};
        bsp_send(0, tag, &L->P.v[IDX(&L->P, k + L->h, 1)], (bsp_size_t)(p->cols * sizeof(double)));
    }
    if (L->n > 0) {
        int tp[2] = {TAG_POB, L->ini}, ti[2] = {TAG_INF, L->ini};
        bsp_send(0, tp, L->pob, (bsp_size_t)((size_t)(p->anios + 1) * L->n * sizeof(double)));
        bsp_send(0, ti, L->inf, (bsp_size_t)((size_t)(p->anios + 1) * L->n * sizeof(int)));
    }
    int tm[2] = {TAG_METRICAS, L->pid};
    bsp_send(0, tm, &L->m, (bsp_size_t)sizeof L->m);
}

/* pid 0: arma la grilla global, las series (sumas en orden global de filas) y las métricas. */
static int recibir(Local *L, Grilla *final0, Resultado *r0, MetricasBSP *m_todos)
{
    const Params *p = L->p;
    const int A1 = p->anios + 1;
    double *pob = malloc((size_t)A1 * p->filas * sizeof(double));
    int *inf = malloc((size_t)A1 * p->filas * sizeof(int));
    double *tmp = malloc((size_t)A1 * p->filas * sizeof(double));
    r0->poblacion = malloc((size_t)A1 * sizeof(double));
    r0->infestadas = malloc((size_t)A1 * sizeof(int));
    if (!pob || !inf || !tmp || !r0->poblacion || !r0->infestadas ||
        grilla_crear(final0, p->filas, p->cols, 1) != 0) {
        fprintf(stderr, "simular_bsp: sin memoria en el procesador 0\n");
        return -1;
    }
    bsp_nprocs_t nmsg;
    bsp_size_t total;
    bsp_qsize(&nmsg, &total);
    for (int k = 0; k < nmsg; k++) {
        bsp_size_t bytes;
        int tag[2];
        bsp_get_tag(&bytes, tag);
        if (tag[0] == TAG_FILA) {
            bsp_move(&final0->v[IDX(final0, tag[1] + 1, 1)], bytes);
        } else if (tag[0] == TAG_POB || tag[0] == TAG_INF) {
            /* llegan como [anio][fila local]; se guardan como [anio][fila global] */
            int ini = tag[1];
            size_t elem = tag[0] == TAG_POB ? sizeof(double) : sizeof(int);
            int nf = (int)(bytes / (bsp_size_t)(elem * A1));
            bsp_move(tmp, bytes);
            for (int a = 0; a < A1; a++)
                if (tag[0] == TAG_POB)
                    memcpy(&pob[(size_t)a * p->filas + ini], &tmp[(size_t)a * nf], nf * elem);
                else
                    memcpy(&inf[(size_t)a * p->filas + ini], &((int *)tmp)[(size_t)a * nf], nf * elem);
        } else if (tag[0] == TAG_METRICAS) {
            bsp_move(&m_todos[tag[1]], bytes);
        }
    }
    double tmax = 0.0;
    for (int q = 0; q < L->np; q++)
        if (m_todos[q].t_total > tmax)
            tmax = m_todos[q].t_total;
    for (int a = 0; a < A1; a++) {
        double s = 0.0;
        int c = 0;
        for (int f = 0; f < p->filas; f++) {
            s += pob[(size_t)a * p->filas + f];
            c += inf[(size_t)a * p->filas + f];
        }
        r0->poblacion[a] = s;
        r0->infestadas[a] = c;
    }
    r0->t_microescala = L->t_micro;
    r0->t_emision = L->t_disp;
    r0->t_actualizacion = L->t_act;
    r0->t_total = tmax;
    free(pob);
    free(inf);
    free(tmp);
    return 0;
}

/*
 * Vista en vivo: todos mandan sus filas del año a pid 0, que llama a al_anio
 * con el mapa completo. Son 2 superpasos aparte de los de la simulación: el
 * primero junta las filas y el segundo hace que todos esperen al dibujo. Así
 * la pausa entre cuadros no aparece en w, h, espera ni t_total.
 */
static void mostrar(Local *L, int anio)
{
    if (!L->al_anio)
        return;
    double t0 = bsp_time();
    int tag[2] = {TAG_VISTA, L->ini};
    bsp_send(0, tag, &L->P.v[IDX(&L->P, L->h, 0)],
             (bsp_size_t)((size_t)L->n * L->P.ancho * sizeof(double)));
    bsp_sync();
    if (L->pid == 0) {
        bsp_nprocs_t nmsg;
        bsp_size_t total;
        bsp_qsize(&nmsg, &total);
        for (int k = 0; k < nmsg; k++) {
            bsp_size_t bytes;
            bsp_get_tag(&bytes, tag);
            bsp_move(&L->mapa.v[IDX(&L->mapa, tag[1] + L->mapa.halo, 0)], bytes);
        }
        double s = 0.0;
        int c = 0;
        for (int f = 0; f < L->p->filas; f++) {
            double sf = 0.0;        /* por fila y luego en orden de filas, como en recibir() */
            for (int j = 0; j < L->p->cols; j++) {
                double x = L->mapa.v[IDX(&L->mapa, f + L->mapa.halo, j + 1)];
                sf += x;
                c += x > 0.0;
            }
            s += sf;
        }
        L->serie.poblacion[anio] = s;
        L->serie.infestadas[anio] = c;
        L->al_anio(&L->mapa, anio, &L->serie, L->ctx);
    }
    bsp_sync();
    L->t_vista += bsp_time() - t0;
}

int simular_bsp(const Params *p, char diseno, const char *inicial, Grilla *final0,
                Resultado *r0, MetricasBSP *m_todos)
{
    return simular_bsp_cada_anio(p, diseno, inicial, final0, r0, m_todos, NULL, NULL);
}

int simular_bsp_cada_anio(const Params *p, char diseno, const char *inicial, Grilla *final0,
                          Resultado *r0, MetricasBSP *m_todos, AlAnio al_anio, void *ctx)
{
    Local L;
    memset(&L, 0, sizeof L);
    L.p = p;
    L.al_anio = al_anio;
    L.ctx = ctx;
    L.pid = bsp_pid();
    L.np = bsp_nprocs();
    int fin;
    reparto_filas(p->filas, L.np, L.pid, &L.ini, &fin);
    L.n = fin - L.ini;
    L.h = halo_necesario(p, diseno);
    L.m.filas = L.n;

    /* Todos conocen el reparto: la validación es la misma en todos, sin comunicar. */
    int min_filas = p->filas / L.np;
    if (min_filas < L.h) {
        if (L.pid == 0)
            fprintf(stderr, "diseño %c: cada procesador necesita al menos %d filas "
                    "(hay %d filas para %d procesadores)\n", diseno, L.h, p->filas, L.np);
        return -1;
    }

    bsp_size_t tagsize = 2 * sizeof(int);
    bsp_set_tagsize(&tagsize);
    bsp_sync();

    int err = grilla_crear(&L.P, L.n, p->cols, L.h) | grilla_crear(&L.I, L.n, p->cols, L.h) |
              grilla_crear(&L.E, L.n, p->cols, L.h) | grilla_crear(&L.S, L.n, p->cols, L.h) |
              grilla_crear(&L.Pn, L.n, p->cols, L.h);
    L.pob = malloc((size_t)(p->anios + 1) * L.n * sizeof(double));
    L.inf = malloc((size_t)(p->anios + 1) * L.n * sizeof(int));
    if (al_anio && L.pid == 0) {
        err |= grilla_crear(&L.mapa, p->filas, p->cols, 1);
        L.serie.poblacion = calloc((size_t)p->anios + 1, sizeof(double));
        L.serie.infestadas = calloc((size_t)p->anios + 1, sizeof(int));
        err |= !L.serie.poblacion || !L.serie.infestadas;
    }
    if (err || !L.pob || !L.inf) {
        bsp_abort("simular_bsp: sin memoria en el procesador %d\n", L.pid);
        return -1;
    }
    /* Si la condición inicial falla, falla igual en todos (todos leen lo mismo). */
    int rc = inicial_aplicar(&L.P, p, inicial, L.ini);
    if (rc == 0) {
        registrar(&L, 0);
        bsp_sync();     /* todos empiezan a medir juntos: la preparación no entra en t_total */
        double t0 = bsp_time();
        mostrar(&L, 0);
        for (int a = 0; a < p->anios; a++) {
            if (diseno == 'B')
                anio_B(&L, a);
            else
                anio_A(&L, a);
            mostrar(&L, a + 1);
        }
        L.m.t_total = bsp_time() - t0 - L.t_vista;

        juntar(&L);
        bsp_sync();
        if (L.pid == 0 && recibir(&L, final0, r0, m_todos) != 0)
            rc = -1;
    }
    grilla_liberar(&L.P); grilla_liberar(&L.I); grilla_liberar(&L.E);
    grilla_liberar(&L.S); grilla_liberar(&L.Pn);
    if (al_anio && L.pid == 0) {
        grilla_liberar(&L.mapa);
        resultado_liberar(&L.serie);
    }
    free(L.pob);
    free(L.inf);
    return rc;
}
