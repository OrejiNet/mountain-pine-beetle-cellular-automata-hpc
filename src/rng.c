#include "rng.h"

/* Finalizador de SplitMix64 (Steele, Lea y Flood 2014). */
static inline uint64_t mix(uint64_t z)
{
    z += 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

uint64_t rng_base(uint64_t semilla, int anio, int64_t celda)
{
    uint64_t h = mix(semilla);
    h = mix(h ^ (uint64_t)(int64_t)(anio + 1));
    return mix(h ^ (uint64_t)celda);
}

double uniforme(uint64_t semilla, int anio, int64_t celda, int64_t flujo)
{
    return uniforme_desde(rng_base(semilla, anio, celda), flujo);   /* 53 bits altos -> [0, 1) */
}
