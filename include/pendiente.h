/*
 * pendiente.h — marca de "falta implementar".
 *
 * Todas las funciones del esqueleto llaman a PENDIENTE(): el programa compila,
 * pero si se llega a una función sin implementar, avisa dónde y termina.
 * Al implementar una función, borren su PENDIENTE().
 */
#ifndef MPB_PENDIENTE_H
#define MPB_PENDIENTE_H

#include <stdio.h>
#include <stdlib.h>

#define PENDIENTE(que)                                                          \
    do {                                                                        \
        fprintf(stderr, "TODO: falta implementar %s (%s:%d)\n", (que),         \
                __FILE__, __LINE__);                                            \
        exit(EXIT_FAILURE);                                                     \
    } while (0)

#endif
