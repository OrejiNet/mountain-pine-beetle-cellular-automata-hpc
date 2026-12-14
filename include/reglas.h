/*
 * reglas.h — las reglas de transición de un año (forma local, "gather").
 *
 * Orden dentro de un año (Liu & Estep 2025):
 *   1. microescala   : nacimientos y muertes dentro de cada celda
 *   2. inclusion     : qué celdas participan en la dispersión (sorteo p_I)
 *   3. emision       : cuánto emite cada celda (E) y cuánto entrega a cada vecina (S)
 *   4. actualizacion : cada celda junta lo que le llega y se sortea la supervivencia
 *
 * Todas trabajan en coordenadas con relleno. Las que reciben [i0, i1) recorren
 * esas filas con relleno (para que el diseño B pueda calcular filas de halo);
 * actualizacion recorre sólo las filas propias.
 *
 * fila_global0 = fila global de la primera fila propia (0 sin BSP). La fila
 * con relleno i corresponde a la fila global fila_global0 + (i - halo).
 * Las celdas fuera del mapa (columna de relleno o fila global fuera de
 * [0, p->filas)) son celdas auxiliares absorbentes: P = 0, nunca emiten,
 * siempre cuentan como incluidas (reciben su parte y la pierden).
 *
 * OpenMP: #pragma omp parallel for sobre filas. Doble buffer (actualizacion
 * lee P y escribe Pn), gather (cada celda suma lo que le llega) y azar sólo
 * con rng.h.
 */
#ifndef MPB_REGLAS_H
#define MPB_REGLAS_H

#include "grilla.h"
#include "params.h"

/*
 * Regla 1 (en sitio). Para cada celda del mapa en las filas [i0, i1):
 *   n0 = lround(pi * C); si n0 == 0 se salta
 *   M réplicas de N pasos; en cada paso un u = uniforme(semilla, anio, celda, r*N + k):
 *       nace si u < b*n*(1 - n/C)/N; muere si u < b*n*(1 - n/C)/N + d*n/N
 *   pi = (suma de los n finales) / (M*C)
 * schedule(static) o schedule(dynamic) según p->schedule_dinamico.
 */
void microescala(Grilla *P, const Params *p, int anio, int fila_global0, int i0, int i1);

/*
 * Inclusión. Escribe I = 1.0 o 0.0 en las filas [i0, i1). Fuera del mapa o
 * con p->inclusion == 0: I = 1 sin leer vecinos. Si no:
 *   w = vecinas con P > 0 (+1 si P(x) > 0), dmax = max |P(x) - P(vecina)|
 *   p_I = w/(1+w) * dmax;  I = uniforme(..., FLUJO_INCLUSION) < p_I
 * Necesita P en las filas [i0-1, i1+1).
 */
void inclusion(const Grilla *P, Grilla *I, const Params *p, int anio, int fila_global0,
               int i0, int i1);

/*
 * Regla 2 (emisión). En las filas [i0, i1), para x del mapa con I(x) = 1:
 *   m = incluidas en V(x) (contando x), media = promedio de P sobre esas
 *   si P(x) > 0 y P(x) >= media:  E = gamma1*(P - media),  S = gamma2*E/m
 *   si no, E = S = 0.  Fuera del mapa o I(x) = 0: E = S = 0.
 * Necesita P e I en las filas [i0-1, i1+1).
 */
void emision(const Grilla *P, const Grilla *I, Grilla *E, Grilla *S, const Params *p,
             int fila_global0, int i0, int i1);

/*
 * Regla 3 (actualización), sobre las filas propias. Escribe el año t+1 en Pn.
 *   llegada = I(x) ? S(x) + suma de S de las 6 vecinas : 0
 *   contribuyente (E > 0):          Pn = P - E + llegada
 *   no contribuyente, llegada > 0:  si supervivencia_paper o P == 0, sorteo
 *       u < phi + rho*(4/pi)*atan(P + llegada) -> Pn = P + llegada; si no Pn = 0
 *     (sin sorteo: Pn = P + llegada)
 *   resto:                          Pn = P
 *   al final Pn = min(Pn, 1).  Necesita S en las filas propias +-1.
 */
void actualizacion(const Grilla *P, const Grilla *I, const Grilla *E, const Grilla *S,
                   Grilla *Pn, const Params *p, int anio, int fila_global0);

#endif
