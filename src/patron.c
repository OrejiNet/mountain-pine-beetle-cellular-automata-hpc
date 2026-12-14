#include "patron.h"
#include "hexgrid.h"

void patron_estadisticas(const Grilla *P, int *afectadas, double *densidad_media, double *complejidad)
{
    int na = 0;
    long vecinas = 0;
    double suma = 0.0;
    for (int f = 0; f < P->filas; f++) {
        int i = P->halo + f;
        for (int j = 1; j <= P->cols; j++) {
            double v = P->v[IDX(P, i, j)];
            if (!(v > 0.0))
                continue;
            na++;
            suma += v;
            const int (*vec)[2] = vecinos_de(j);
            for (int k = 0; k < 6; k++) {
                int fi = f + vec[k][0], jj = j + vec[k][1];
                if (fi < 0 || fi >= P->filas || jj < 1 || jj > P->cols)
                    continue;
                if (P->v[IDX(P, P->halo + fi, jj)] > 0.0)
                    vecinas++;
            }
        }
    }
    *afectadas = na;
    *densidad_media = suma / ((double)P->filas * P->cols);
    *complejidad = na > 0 ? (6.0 * na - (double)vecinas) / na : 0.0;
}
