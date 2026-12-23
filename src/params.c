#include <stdio.h>

#include "params.h"

static int falla(const char *motivo)
{
    fprintf(stderr, "parámetros inválidos: %s\n", motivo);
    return 1;
}

int params_validar(const Params *p)
{
    if (p->filas < 1 || p->cols < 1 || p->anios < 1)
        return falla("filas, cols y anios deben ser >= 1");
    if (p->C < 1 || p->N < 1 || p->M < 1)
        return falla("C, N y M deben ser >= 1");
    /* Condiciones escritas en positivo: así también se rechaza NaN. */
    if (!(p->gamma1 >= 0 && p->gamma1 <= 1 && p->gamma2 >= 0 && p->gamma2 <= 1))
        return falla("gamma1 y gamma2 deben estar en [0, 1]");
    if (!(p->phi >= 0 && p->rho >= 0 && (p->ps_saturado || p->phi + p->rho <= 1)))
        return falla("se necesita phi, rho >= 0 y phi + rho <= 1");
    if (!(p->b >= 0 && p->d >= 0 && p->b * p->C / (4.0 * p->N) + p->d * p->C / (double)p->N <= 1))
        return falla("b*C/(4N) + d*C/N debe ser <= 1 (aumentar N)");
    return 0;
}
