# Vista en vivo de la simulación

La opción `--vivo` dibuja el mapa en la terminal al final de cada año, mientras el
programa corre. No cambia la simulación: el resultado (`final.csv`, `series.csv`)
es idéntico con y sin `--vivo`, y el tiempo del dibujo no se cuenta en el tiempo
medido.

Funciona en las dos versiones: OpenMP (`build/simular`, con las franjas de cada
hebra H0, H1…) y BSP (`build/simular_bsp`, con las de cada proceso P0, P1…).

## 1. Instalar las herramientas (una vez, en Ubuntu/WSL)

```bash
sudo apt update && sudo apt install -y build-essential openmpi-bin libopenmpi-dev python3-venv git
```

Para la versión BSP hace falta además BSPonMPI:

```bash
scripts/instalar_bsponmpi.sh
```

En WSL conviene clonar el repositorio dentro de Ubuntu (por ejemplo en `~/mpb`) y
no usar la carpeta de Windows (`/mnt/c/...`): allí los scripts quedan con fin de
línea de Windows y bash no los ejecuta.

## 2. Compilar y probar

Desde la raíz del repositorio:

```bash
make && make bsp
make test && make test-bsp
```

## 3. Ejecutar

Antes de lanzar el comando, **maximiza la terminal** (o achica la letra con
`Ctrl` + `-`): el tamaño se lee al partir y define cuánto del mapa se ve.

```bash
bash scripts/vivo.sh 4 2      # BSP: 4 procesos x 2 hebras, 200 años
bash scripts/vivo.sh 1 8      # sólo OpenMP, 8 hebras
```

El script arma el comando completo y le pasa a `mpirun` el tamaño de la terminal.
Las opciones que siguen se agregan al final, por ejemplo
`bash scripts/vivo.sh 4 2 --pausa-ms 50`. Sin el script, la versión OpenMP se corre así:

```bash
OMP_NUM_THREADS=8 ./build/simular --filas 60 --cols 60 --anios 200 --inicial centro --vivo emoji --salida /tmp/vivo
```

- `--vivo emoji` (el que usamos) dibuja un 🌲 por celda sobre un fondo del color de la densidad, y 🪲 donde llegan escarabajos.
  `--vivo simbolos` es la variante en texto (`♠` y `ж` coloreados), para terminales sin emoji.
- `--pausa-ms N` fija la pausa entre años (por defecto 100 ms: 200 años duran unos 20 s).
- `--salida /tmp/vivo` deja los archivos de la corrida fuera del repositorio
  (por defecto se escriben en `resultados/`).
- `Ctrl` + `C` detiene la animación.

## Qué muestra

| Elemento | Significado |
|---|---|
| Encabezado | Año, barra de avance, celdas con escarabajos y población total Σπ |
| `P0`, `P1`… | Franja de filas que calcula cada proceso BSP |
| `H0`, `H1`… | Sin BSP: franja de filas que calcula cada hebra (`schedule(static)`) |
| 🌲 sobre fondo oscuro | Celda sin escarabajos |
| Fondo amarillo → granate | Densidad de escarabajos π en 5 clases: ≤0,2 · 0,2–0,4 · 0,4–0,6 · 0,6–0,75 · >0,75 |
| 🪲 | Llegaron escarabajos ese año |
| Fondo café | Tuvo escarabajos y hoy no tiene |

Las clases se concentran entre 0,4 y 0,8 porque la población de una celda
tiende al equilibrio de la regla 1, π\* = 1 − d/b = 0,8.

La grilla hexagonal se dibuja girada: cada línea de texto es una columna del mapa
y las columnas impares van corridas un carácter, como en un panal.

## Qué se ve al terminar (BSP)

Una línea por proceso con su cómputo `w`, su espera en `bsp_sync` y los datos
enviados `h`. Con el foco en el centro, P1 y P2 trabajan mucho más que P0 y P3,
que casi todo el tiempo esperan: es el desbalance de carga, visible en el mapa.

## Dónde está el código

- `src/vista.c`, `include/vista.h`: el dibujo (colores ANSI de 24 bits y
  caracteres Unicode, sin bibliotecas).
- `simular_cada_anio` en `src/simulacion.c`: llama al dibujo al final de cada año.
- `mostrar` en `src/bsp_sim.c`: con `--vivo`, el proceso 0 junta las filas de todos
  al final de cada año. Son superpasos aparte, que no se cuentan en el tiempo ni en
  las métricas.
- `scripts/vivo.sh`: el comando de la demostración.
- `--vivo` y `--pausa-ms` en `src/cli.c`.
