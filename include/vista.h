/*
 * vista.h — animación del mapa en la terminal mientras corre la simulación.
 *
 * Se activa con --vivo simbolos|emoji. Cada año se dibuja el mapa como un
 * bosque: un pino por celda, coloreado según la densidad de escarabajos π.
 * Sólo usa texto (colores ANSI de 24 bits y caracteres Unicode), sin
 * bibliotecas. No cambia la simulación: sólo lee la grilla al final de cada año.
 *
 * La grilla hexagonal (columnas impares medio paso abajo) se dibuja girada:
 * cada columna del mapa es una línea de texto y las líneas de columnas
 * impares van corridas un carácter a la derecha, como en un panal.
 */
#ifndef MPB_VISTA_H
#define MPB_VISTA_H

#include <stddef.h>

enum { VISTA_NO = 0, VISTA_SIMBOLOS = 1, VISTA_EMOJI = 2 };

typedef struct {
    int modo, pausa_ms;
    int filas, cols, anios;     /* mapa completo y años de la corrida */
    int procesos, hebras;
    int sin_franjas;            /* 1: no rotular hebras (schedule dynamic: no tienen filas fijas) */
    int f0, nf, c0, nc;         /* ventana dibujada: filas f0..f0+nf-1, columnas c0..c0+nc-1 */
    double *antes;              /* π del año anterior en la ventana (nf * nc) */
    unsigned char *tuvo;        /* 1 si la celda tuvo escarabajos algún año */
    char *buf;                  /* el cuadro se arma completo y se escribe de una vez */
    size_t largo, cap;
} Vista;

/* Prepara la terminal y la ventana del mapa que cabe en ella. 0 o -1 (sin memoria). */
int vista_iniciar(Vista *v, int modo, int pausa_ms, int filas, int cols, int anios,
                  int procesos, int hebras);

/* Dibuja el año `anio` y espera pausa_ms. La densidad de la celda (k, c) del
 * mapa (desde 0) es val[(k + fila0) * ancho + c + col0]. */
void vista_cuadro(Vista *v, const double *val, size_t ancho, int fila0, int col0,
                  int anio, double poblacion, int infestadas);

/* Deja el último cuadro en pantalla, devuelve el cursor e imprime el cierre.
 * Con t_computo < 0 (la simulación falló) sólo restaura la terminal. */
void vista_terminar(Vista *v, double t_computo);

#endif
