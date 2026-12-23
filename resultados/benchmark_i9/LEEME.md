# Mediciones en el i9-11900K (8 núcleos, 16 hebras de hardware) — 22-12-2026

Grilla 256×256, inicial uniforme (bosque ocupado entero). No se mezclan con
`resultados/benchmark` (i7-11370H): son máquinas distintas.

## Las que usan la presentación y el informe: 200 años

- `openmp_windows_200_anios.csv`: OpenMP compilado para Windows (MSYS2, gcc 16.1), con una
  hebra por núcleo físico hasta 8 y dos por núcleo con 16 (afinidad del proceso).
- `wsl_200_anios.csv`: todas las combinaciones p × h de BSP, diseño A, en Ubuntu (WSL2).

Mediana de 3 corridas intercaladas. Los archivos `_50_anios` son lo mismo con 50 años.

## Las otras que usan la presentación y el informe

- `ab_50_anios.csv`: diseño A contra B, 50 años, 5 corridas intercaladas (WSL2). Se cita p = 16, que
  ocupa toda la máquina y es la medición más estable. Modelo: B tarda 50 · (6 filas · 2,27 ms − L) =
  0,68 s más; medido 0,63 s. (2,27 ms = tiempo por fila del diseño A en esa misma corrida.)
- `desbalance_bsp.csv` (WSL2) y `desbalance_hebras_windows.csv` (8 hebras, núcleos fijos): 5 corridas.
- `espera_activa.csv`: por qué 4 × 8 es lento. Con `OMP_WAIT_POLICY=passive` baja de 6,04 a 1,95 s (50 años).
- `region_paralela.csv`: costo de abrir y cerrar una región paralela vacía de OpenMP.
- `gl_p{2,4,8,16}*`: G y L. Con p = 16 los procesos comparten núcleo y L sube a 69 µs.
- `calibracion_windows.csv`: `calibrar` con 100 × 10 simulaciones de 70 años, 3 corridas, núcleos fijos.
  La corrida principal (1000 × 50, 16 hebras) tardó 217,4 s y su salida es idéntica, byte a byte, a
  `resultados/calibracion/simulaciones.csv`, hecha en el i7 con Linux.

La carpeta `informe/` la genera `scripts/consolidar_i9.py`: son estos mismos datos, en el formato que leen
`graficar.py` y `tablas_informe.py`. En `scripts/` están los programas con que se midió, tal como se
corrieron: los de WSL2 suponen el repositorio compilado en `~/mpb`, y los de Windows, `simular.exe` y
`calibrar.exe` junto al script.

## Las de 10 años

Mediana de 5 corridas tras una de calentamiento: `openmp_windows.csv` (Windows) y el resto
de los CSV (`scripts/experimentos.sh` en WSL2). **En las de WSL2 no usar los totales p × h de
2, 4 y 8, ni `ab.csv` ni `desbalance.csv`:** duran menos de 2 s y varían mucho (la misma
configuración 4×1 dio 0,76, 1,02 y 1,15 s).

## Por qué WSL2 rinde menos entre 2 y 8

Windows decide en qué núcleo físico corre cada procesador virtual y a veces pone dos en el
mismo. En Windows, 4 hebras (10 años) tardan 0,70 s con un núcleo para cada una y 1,31 s en
sólo dos núcleos. Fijar los núcleos desde Ubuntu o limitar WSL a 8 procesadores no lo evita.
En corridas largas el efecto se promedia: los tiempos son repetibles, pero mayores.

## El speedup no depende de los años

OpenMP con 8 hebras en Windows: 7,30× (10 años), 7,32× (50) y 7,42× (200).
