#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE             /* ioctl(TIOCGWINSZ) con -std=c11 */
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L     /* nanosleep */
#endif

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vista.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <signal.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#endif

/* ---------- colores y caracteres ---------------------------------------- */

typedef struct { int r, g, b; } Color;

static const Color SUELO  = {12, 24, 16};     /* fondo del bosque */
static const Color SUELO2 = {22, 38, 27};     /* franjas alternas: una por proceso o hebra */
static const Color PINO1  = {52, 150, 72};    /* pino sin escarabajos (dos tonos) */
static const Color PINO2  = {32, 112, 52};
static const Color LLEGA  = {255, 255, 255};  /* escarabajos que llegaron este año */
static const Color TUVO   = {124, 100, 76};   /* tuvo escarabajos, hoy sin ellos */
static const Color TEXTO  = {200, 210, 200};

#define PINO    "\xE2\x99\xA0"          /* ♠ */
#define BICHO   "\xD0\xB6"              /* ж */
#define E_PINO  "\xF0\x9F\x8C\xB2"      /* 🌲 */
#define E_BICHO "\xF0\x9F\xAA\xB2"      /* 🪲 */

/*
 * Densidad π en clases de color bien distintas. La población tiende al
 * equilibrio de la regla 1, π* = 1 - d/b = 0,8, así que la mayoría de las
 * celdas infestadas queda entre 0,55 y 0,85: las clases se reparten en ese
 * rango y no en [0, 1] parejo.
 */
#define NCLASES 5
static const double LIMITE[NCLASES - 1] = {0.2, 0.4, 0.6, 0.75};
static const char *const ETIQUETA[NCLASES] = {"≤0,2", "0,2–0,4", "0,4–0,6", "0,6–0,75", ">0,75"};
static const Color CLASE[NCLASES] = {
    {235, 225, 90},     /* amarillo */
    {245, 170, 50},     /* naranjo claro */
    {235, 105, 35},     /* naranjo */
    {215, 40, 40},      /* rojo */
    {140, 20, 60},      /* granate: cerca de la capacidad */
};

static int clase_pi(double x)
{
    int k = 0;
    while (k < NCLASES - 1 && x > LIMITE[k])
        k++;
    return k;
}

static Color color_pi(double x) { return CLASE[clase_pi(x)]; }

/* Versión oscura de un color, para el fondo del modo emoji. */
static Color oscuro(Color c, double f)
{
    Color o = {(int)(c.r * f), (int)(c.g * f), (int)(c.b * f)};
    return o;
}

/* ---------- armado del cuadro ------------------------------------------- */

static void ap(Vista *v, const char *fmt, ...)
{
    for (;;) {
        va_list args;
        va_start(args, fmt);
        int n = vsnprintf(v->buf + v->largo, v->cap - v->largo, fmt, args);
        va_end(args);
        if (n < 0)
            return;
        if (v->largo + (size_t)n < v->cap) {
            v->largo += (size_t)n;
            return;
        }
        size_t cap = 2 * v->cap + (size_t)n;
        char *b = realloc(v->buf, cap);
        if (!b)
            return;
        v->buf = b;
        v->cap = cap;
    }
}

static void tinta(Vista *v, Color c)  { ap(v, "\033[38;2;%d;%d;%dm", c.r, c.g, c.b); }
static void fondo(Vista *v, Color c)  { ap(v, "\033[48;2;%d;%d;%dm", c.r, c.g, c.b); }

static int igual(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

/* En el mapa el color se escribe sólo cuando cambia: el cuadro pesa varias veces menos. */
typedef struct { Color t, f; int hay_t, hay_f; } Pincel;
static void p_tinta(Vista *v, Pincel *p, Color c)
{
    if (!p->hay_t || !igual(p->t, c)) { tinta(v, c); p->t = c; p->hay_t = 1; }
}
static void p_fondo(Vista *v, Pincel *p, Color c)
{
    if (!p->hay_f || !igual(p->f, c)) { fondo(v, c); p->f = c; p->hay_f = 1; }
}

/* Número con coma decimal. */
static const char *coma(char *s, size_t n, double x, int dec)
{
    snprintf(s, n, "%.*f", dec, x);
    char *p = strchr(s, '.');
    if (p)
        *p = ',';
    return s;
}

/* Franja (proceso o hebra) a la que va la fila k al repartir `filas` entre n,
 * igual que reparto_filas de BSP y que schedule(static) de OpenMP. */
static int franja(int filas, int n, int k)
{
    if (n > filas)
        n = filas;
    int base = filas / n, resto = filas % n;
    int corte = resto * (base + 1);
    return k < corte ? k / (base + 1) : resto + (k - corte) / base;
}

static int franjas(const Vista *v)
{
    return v->procesos > 1 ? v->procesos : v->sin_franjas ? 1 : v->hebras;
}

/* ---------- terminal ----------------------------------------------------- */

static void tam_terminal(int *lineas, int *columnas)
{
    *lineas = 50;
    *columnas = 120;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO i;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &i)) {
        *lineas = i.srWindow.Bottom - i.srWindow.Top + 1;
        *columnas = i.srWindow.Right - i.srWindow.Left + 1;
    }
#else
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0) {
        *lineas = w.ws_row;
        *columnas = w.ws_col;
        return;
    }
    /* Bajo mpirun la salida no es la terminal: scripts/vivo.sh pasa el tamaño. */
    const char *l = getenv("LINES"), *c = getenv("COLUMNS");
    if (l && c && atoi(l) > 0 && atoi(c) > 0) {
        *lineas = atoi(l);
        *columnas = atoi(c);
    }
#endif
}

/* Colores normales, cursor visible y líneas largas otra vez con salto. */
#define RESTAURA "\033[0m\033[?25h\033[?7h"

#ifndef _WIN32
/* Ctrl+C a mitad de la animación: deja la terminal como estaba. */
static void cortar(int s)
{
    ssize_t r = write(STDOUT_FILENO, RESTAURA "\n", sizeof RESTAURA);
    (void)r;
    _exit(128 + s);
}
#endif

static void dormir(int ms)
{
    if (ms <= 0)
        return;
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec t = {ms / 1000, (long)(ms % 1000) * 1000000L};
    nanosleep(&t, NULL);
#endif
}

int vista_iniciar(Vista *v, int modo, int pausa_ms, int filas, int cols, int anios,
                  int procesos, int hebras)
{
    memset(v, 0, sizeof *v);
    v->modo = modo;
    v->pausa_ms = pausa_ms > 0 ? pausa_ms : 100;
    v->filas = filas;
    v->cols = cols;
    v->anios = anios;
    v->procesos = procesos;
    v->hebras = hebras;

#ifdef _WIN32
    /* Consola de Windows: UTF-8 y secuencias ANSI. */
    SetConsoleOutputCP(CP_UTF8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD m;
    if (GetConsoleMode(h, &m))
        SetConsoleMode(h, m | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */);
#endif

    /* Lo que cabe: una línea por columna del mapa y dos caracteres por fila,
     * más 8 líneas de encabezado y leyenda. Se muestra el centro del mapa. */
    int lineas, columnas;
    tam_terminal(&lineas, &columnas);
    int max_nc = lineas - 8, max_nf = (columnas - 4) / 2;
    if (max_nc < 10) max_nc = 10;
    if (max_nf < 10) max_nf = 10;
    /* Recuadro parejo: 2 caracteres de ancho por 1 línea de alto se ven casi cuadrados. */
    int lado = max_nc < max_nf ? max_nc : max_nf;
    v->nc = cols < lado ? cols : lado;
    v->nf = filas < lado ? filas : lado;
    v->c0 = (cols - v->nc) / 2;
    v->f0 = (filas - v->nf) / 2;

    size_t n = (size_t)v->nf * (size_t)v->nc;
    v->antes = calloc(n, sizeof *v->antes);
    v->tuvo = calloc(n, 1);
    v->cap = 1 << 16;
    v->buf = malloc(v->cap);
    if (!v->antes || !v->tuvo || !v->buf)
        return -1;

    /* Limpia la pantalla, esconde el cursor y corta las líneas largas en vez de
     * pasarlas a la siguiente (si no, el cuadro no cabe y la pantalla se desplaza). */
    fputs("\033[2J\033[?25l\033[?7l", stdout);
#ifndef _WIN32
    if (procesos == 1)          /* con BSP, mpirun recibe la señal y vivo.sh restaura */
        signal(SIGINT, cortar);
#endif
    return 0;
}

/* Línea con el nombre de cada franja (P0, P1… o H0, H1…) sobre su tramo. */
static void etiquetas(Vista *v)
{
    int n = franjas(v);
    int ancho = 2 * v->nf + 3;
    char linea[1024];
    if (n <= 1 || ancho >= (int)sizeof linea) {
        ap(v, "\033[K\n");
        return;
    }
    memset(linea, ' ', (size_t)ancho);
    linea[ancho] = '\0';
    char letra = v->procesos > 1 ? 'P' : 'H';
    int fin_ultima = 0;
    for (int b = 0; b < n && b < v->filas; b++) {
        /* filas [ini, fin) de la franja b dentro de la ventana */
        int ini = -1, fin = -1;
        for (int k = 0; k < v->nf; k++)
            if (franja(v->filas, n, v->f0 + k) == b) {
                if (ini < 0) ini = k;
                fin = k + 1;
            }
        if (ini < 0)
            continue;
        char nombre[8];
        int largo = snprintf(nombre, sizeof nombre, "%c%d", letra, b);
        int x = 2 + (ini + fin) - largo / 2;      /* centro del tramo: 2 caracteres por fila */
        if (x < fin_ultima)
            x = fin_ultima;
        if (x + largo > ancho)
            continue;
        memcpy(linea + x, nombre, (size_t)largo);
        fin_ultima = x + largo + 1;
    }
    tinta(v, TEXTO);
    ap(v, "%s\033[0m\033[K\n", linea);
}

void vista_cuadro(Vista *v, const double *val, size_t ancho, int fila0, int col0,
                  int anio, double poblacion, int infestadas)
{
    char s1[32];
    v->largo = 0;
    ap(v, "\033[H\033[0m");

    /* Encabezado */
    if (v->procesos > 1)
        ap(v, "  \033[1mEscarabajo del pino de montaña\033[0m · simulación en vivo · grilla %d × %d · %d procesos × %d hebras\033[K\n",
           v->filas, v->cols, v->procesos, v->hebras);
    else
        ap(v, "  \033[1mEscarabajo del pino de montaña\033[0m · simulación en vivo · grilla %d × %d · %d hebras OpenMP\033[K\n",
           v->filas, v->cols, v->hebras);
    int lleno = v->anios > 0 ? 30 * anio / v->anios : 30;
    ap(v, "  Año %3d / %d  ", anio, v->anios);
    tinta(v, PINO1);
    for (int k = 0; k < 30; k++)
        ap(v, k < lleno ? "█" : "░");
    ap(v, "\033[0m %3d %%\033[K\n", v->anios > 0 ? 100 * anio / v->anios : 100);
    ap(v, "  Celdas con escarabajos: \033[1m%d\033[0m   Población total Σπ: \033[1m%s\033[0m\033[K\n",
       infestadas, coma(s1, sizeof s1, poblacion, 1));
    etiquetas(v);

    /* Mapa: una línea por columna; las columnas impares, corridas a la derecha. */
    int n = franjas(v);
    for (int c = 0; c < v->nc; c++) {
        int col = v->c0 + c;
        int impar = col & 1;
        Pincel pin = {0};
        ap(v, "  ");
        if (impar) {
            p_fondo(v, &pin, (n > 1 && franja(v->filas, n, v->f0) % 2) ? SUELO2 : SUELO);
            ap(v, " ");
        }
        for (int k = 0; k < v->nf; k++) {
            int fila = v->f0 + k;
            size_t i = (size_t)k * (size_t)v->nc + (size_t)c;
            double x = val[(size_t)(fila + fila0) * ancho + (size_t)(col + col0)];
            int llega = x > 0.0 && v->antes[i] == 0.0 && anio > 0;
            Color suelo = (n > 1 && franja(v->filas, n, fila) % 2) ? SUELO2 : SUELO;
            Color c_pino = ((fila * 7 + col * 13) % 3 == 0) ? PINO2 : PINO1;
            Color tono = llega ? LLEGA : x > 0.0 ? color_pi(x) : v->tuvo[i] ? TUVO : c_pino;

            if (v->modo == VISTA_EMOJI) {
                p_fondo(v, &pin, x > 0.0 || llega ? oscuro(tono, 0.55) : v->tuvo[i] ? oscuro(TUVO, 0.6) : suelo);
                ap(v, "%s", llega ? E_BICHO : E_PINO);
            } else {
                p_fondo(v, &pin, suelo);
                p_tinta(v, &pin, tono);
                ap(v, llega ? ("\033[1m" BICHO "\033[22m ") : (PINO " "));
            }
            v->antes[i] = x;
            if (x > 0.0)
                v->tuvo[i] = 1;
        }
        if (!impar) {
            ap(v, " ");
        }
        ap(v, "\033[0m\033[K\n");
    }

    /* Leyenda */
    ap(v, "\033[K\n  ");
    if (v->modo == VISTA_EMOJI) {
        fondo(v, SUELO); ap(v, E_PINO); ap(v, "\033[0m sin escarabajos  ");
        for (int k = 0; k < NCLASES; k++) {
            fondo(v, oscuro(CLASE[k], 0.55)); ap(v, E_PINO); ap(v, "\033[0m %s  ", ETIQUETA[k]);
        }
        ap(v, "\033[K\n  ");
        fondo(v, oscuro(LLEGA, 0.55)); ap(v, E_BICHO); ap(v, "\033[0m llegaron este año  ");
        fondo(v, oscuro(TUVO, 0.6)); ap(v, E_PINO); ap(v, "\033[0m tuvo y ya no");
    } else {
        tinta(v, PINO1); ap(v, PINO); ap(v, "\033[0m sin escarabajos  π: ");
        for (int k = 0; k < NCLASES; k++) {
            tinta(v, CLASE[k]); ap(v, PINO); ap(v, "\033[0m %s  ", ETIQUETA[k]);
        }
        ap(v, "\033[K\n  ");
        ap(v, "\033[1m"); tinta(v, LLEGA); ap(v, BICHO); ap(v, "\033[0m llegaron este año  ");
        tinta(v, TUVO); ap(v, PINO); ap(v, "\033[0m tuvo y ya no");
    }
    ap(v, "\033[K\n");
    tinta(v, TEXTO);
    if (v->nf < v->filas || v->nc < v->cols)
        ap(v, "  Color = densidad de escarabajos π. Se ve el centro: filas %d–%d, columnas %d–%d (una línea por columna).",
           v->f0, v->f0 + v->nf - 1, v->c0, v->c0 + v->nc - 1);
    else
        ap(v, "  Color = densidad de escarabajos π. Una línea por columna de la grilla hexagonal.");
    ap(v, "\033[0m\033[K");

    fwrite(v->buf, 1, v->largo, stdout);
    fflush(stdout);
    dormir(v->pausa_ms);
}

void vista_terminar(Vista *v, double t_computo)
{
    char s[32];
    printf(RESTAURA "\n");
    if (t_computo >= 0.0)
        printf("\n  Listo: %d años. Cómputo: %s s (sin contar la pausa entre cuadros).\n",
               v->anios, coma(s, sizeof s, t_computo, 3));
    fflush(stdout);
    free(v->antes);
    free(v->tuvo);
    free(v->buf);
    v->antes = NULL;
    v->tuvo = NULL;
    v->buf = NULL;
}
