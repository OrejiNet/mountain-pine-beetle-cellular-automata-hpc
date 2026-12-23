# Pieza 1 — Parámetros y grilla

**Archivos:** [`include/params.h`](../../include/params.h), [`src/params.c`](../../src/params.c),
[`include/grilla.h`](../../include/grilla.h), [`src/grilla.c`](../../src/grilla.c) · 160 líneas en total.

Empezamos acá porque **todo el resto son índices sobre esta estructura**. Si
esto queda claro, `reglas.c` y `bsp_sim.c` se leen sin dificultad; si no, resultan
difíciles de seguir.

---

# Nivel alto

## El vocabulario

Seis términos que se usan en todo el resto del recorrido. El primer punto
importante: **`mapa` y `grilla` no son lo mismo**, y el código los distingue —
tanto que tiene una función llamada `dentro_mapa()`.

**Celda.** Un trozo de bosque de ~1,8 km de lado. Guarda **un número**: la
densidad de escarabajos, entre 0 y 1. Eso es todo lo que una celda es: un
`double`.

**Mapa.** Las `filas × cols` celdas reales del bosque. Es la parte que tiene
sentido físico: 50×50 celdas = 90×90 km de bosque. En el código, "mapa" siempre
significa esto.

**Relleno** (*padding*; es la palabra que usan los comentarios del código, y
acá también se le dice *marco* cuando se habla de su forma). Las celdas que
rodean al mapa. **No son bosque**: existen sólo para que las reglas no tengan
que preguntar "¿me salí del borde?" en cada acceso. Son `halo` filas arriba y
abajo, y siempre **una** columna a cada lado.

**Halo.** Las filas del relleno, y también el nombre del campo que dice cuántas
son (`grilla.h:24`). Se llaman así porque cuando el mapa se reparte en franjas
entre varios procesadores, cada uno guarda en esas filas **una copia de las
filas del procesador de al lado**: las necesita para poder calcular sus propias
filas del borde, que miran a vecinas que no le pertenecen. Con un solo
procesador el halo existe igual, pero queda en ceros y hace de frontera. Cuántas
filas hacen falta depende del diseño BSP, y eso se ve en la pieza 5.

**El halo es sólo filas.** Las columnas de relleno son siempre una a cada lado,
y el código nunca las llama halo: el `+2` de `ancho = cols + 2` está escrito a
mano y no cambia nunca, mientras que `halo` es un campo variable que vale 1, 2
o 3. La razón es que **el reparto entre procesadores es unidimensional**,
franjas de filas — por eso existe `reparto_filas()` y no hay ninguna
`reparto_columnas()`. Una columna nunca queda partida entre dos procesadores,
así que las columnas de relleno nunca traen datos de nadie: sólo hacen de
frontera, y con una basta porque la vecindad hexagonal alcanza una sola celda
hacia los lados. Las filas hacen los dos trabajos, y por eso son las que varían.

> Nota sobre el vocabulario: en la literatura de *stencils*, "halo" o *ghost
> cells* es todo el anillo de celdas prestadas, por los cuatro lados. Acá la
> palabra se angostó a las filas porque sólo las filas se prestan.

Un **stencil** es un cálculo en que el valor nuevo de cada celda sale de **la
misma fórmula**, aplicada a la celda y a **un conjunto fijo de vecinas
cercanas**, todas **del paso anterior**. Las vecinas se identifican por su
posición relativa ("la de arriba", "la de abajo a la izquierda"), nunca por una
celda concreta del mapa. En este proyecto, $\pi_{ij}(t+1)$ se calcula sólo con
$\pi_{ij}(t)$ y sus vecinas cercanas en el año $t$.

La comparación más fiel es una fórmula de planilla. Se escribe en B2
`=(B2 + A2 + C2 + B1 + B3) / 5` y se copia a las 2500 celdas de la hoja: en
cada una, la fórmula se reinterpreta respecto de dónde quedó, y en D7 pasa a
leer D7, C7, E7, D6 y D8. Una fórmula, toda la planilla, porque las referencias
son relativas. Eso es un stencil, y las referencias relativas son los
desplazamientos `(di, dj)` de las tablas de `hexgrid.c`. La diferencia es sólo
de empaquetado: la planilla guarda la forma y la operación juntas en el texto de
la celda, y C las separa en la lista de desplazamientos y el bucle que la
recorre. (La palabra viene de la plantilla de pintura, pero la planilla explica
mejor la idea.)

En este proyecto, ninguna regla lee más de 7 celdas: la celda y sus 6 vecinas
hexagonales. Pero en un año se encadenan tres lecturas de vecinas (inclusión,
emisión y actualización), así que el valor nuevo puede depender de celdas a
distancia 3, o a distancia 2 sin inclusión estocástica. El conjunto es fijo:
sigue siendo un stencil.

De ahí salen las dos propiedades que hacen paralelizable el problema. Todas las
celdas se pueden calcular a la vez, porque leen el estado viejo y escriben el
nuevo — igual que en la planilla, donde el orden de cálculo no cambia el
resultado. Y la comunicación crece con el **perímetro** de cada franja mientras
el cómputo crece con su **área**, que es por qué conviene repartir por filas. La
forma concreta del stencil es la pieza 2.

Una consecuencia concreta: **el número de procesadores lo limitan las filas, no
las celdas.** Cada procesador necesita al menos `halo` filas propias, y por eso
`bsp_sim.c:244` aborta cuando no alcanza. Con 30 filas y el diseño B no se
pueden pasar de 10 procesadores, por muchas columnas que tenga el mapa.

**Grilla.** El arreglo en memoria: el mapa **más** el relleno. Es más grande
que el mapa, `(filas + 2·halo) × (cols + 2)` celdas.

**Procesador.** En BSP (el modelo de paralelismo del curso, pieza 6) un
procesador es **un proceso del programa, no un núcleo físico**. En este
proyecto todos los procesos corren en la misma máquina, así que conviene no
confundirlos: cuatro procesadores BSP con dos hebras cada uno son ocho núcleos
ocupados. Una **hebra** (*thread*) es cada una de las ramas en que se parte un
bucle **dentro de un mismo proceso**, para que varias filas del mapa se
calculen a la vez; las hebras comparten la memoria, los procesadores no.

```
   GRILLA  = lo que pide calloc, 54 × 52 celdas
   ┌──────────────────────────────────────┐
   │  marco (halo + columnas de relleno)  │
   │   ┌──────────────────────────────┐   │
   │   │                              │   │
   │   │   MAPA = el bosque de verdad │   │
   │   │        50 × 50 celdas        │   │
   │   │                              │   │
   │   │     ← cada casilla es una    │   │
   │   │       CELDA: un solo número  │   │
   │   └──────────────────────────────┘   │
   │                                      │
   └──────────────────────────────────────┘
```

La distinción entre mapa y relleno no es sólo de vocabulario: el código la
consulta todo el tiempo. Por eso [`src/reglas.c:19`](../../src/reglas.c) tiene:

```c
static inline int dentro_mapa(const Params *p, int fg)
{
    return fg >= 0 && fg < p->filas;
}
```

Esa función contesta exactamente la pregunta "esta fila de la grilla, ¿es
bosque de verdad o es marco?". Los comentarios del código usan la palabra en ese
sentido en todas partes: `grilla.h:23` dice "columnas **del mapa** (sin contar
relleno)", `hexgrid.h:6` "la paridad de la columna **del mapa**", `patron.h:4`
"celdas **del mapa** con densidad > 0".

### El mapa existe como archivo

El mapa no es una abstracción: **se puede abrir y leer**. Este es un pedazo de
[`datos/fig26_observado.csv`](../../datos/fig26_observado.csv),
la infestación real digitalizada de la figura 26 del paper (filas 14–18,
columnas 10–17):

```
 0.63  0.63  0.64  0.64  0.64  0.64  0.00  0.00
 0.63  0.62  0.63  0.64  0.64  0.00  0.00  0.00
 0.64  0.63  0.64  0.63  0.64  0.00  0.00  0.00
 0.64  0.64  0.64  0.63  0.64  0.00  0.00  0.00
 0.64  0.64  0.62  0.61  0.63  0.64  0.00  0.00
```

Eso es el mapa: 30 filas × 30 columnas de números. Donde dice 0,64 hay bosque
infestado; donde dice 0,00 no hay nada. Pintando cada número con un color sale
exactamente la imagen roja del relevamiento aéreo.

Y **el autómata es la máquina que convierte un mapa en el mapa del año
siguiente**. Entra el mapa del año $t$, salen los mismos 900 números con otros
valores. Sesenta años son sesenta mapas. El resultado final también es un
archivo: [`resultados/mapa60/final.csv`](../../resultados/mapa60/final.csv), 60
filas × 60 columnas.

## Qué problema resuelven estos dos archivos

Antes de que exista ninguna regla, la simulación necesita contestar dos
preguntas:

**1. ¿Dónde vive el mapa?** El estado del autómata es el mapa de densidades, y
cada año se reescribe entero. Ese mapa necesita un lugar en memoria con tres
propiedades: que recorrerlo sea rápido, que el borde no obligue a poner `if` en
todas partes, y que se pueda partir en franjas para repartirlo entre
procesadores. Eso es `grilla.h`.

**2. ¿Con qué números se calcula?** `Params` tiene **17 campos**: doce números
del modelo, cuatro interruptores y la semilla. Si cada función los recibiera
sueltos, las firmas serían ilegibles y cualquiera podría pasar una combinación
imposible. Eso es `params.h`.

### Qué es un "interruptor"

Un **interruptor** es un campo que no es una cantidad sino una **decisión**:
sólo vale 0 o 1 y elige entre dos comportamientos. En código se llama
*bandera* o *flag*; acá son `int` que valen 0 o 1 y el código los lee con
`if (p->inclusion)`.

La diferencia con una constante es práctica, no de tipo: cambiar `gamma1` mueve
un número dentro de la misma fórmula, y el programa hace exactamente lo mismo
de antes con otro resultado. Cambiar `inclusion` hace que **una regla entera se
ejecute o no**, y hasta cambia cuánta memoria se reserva, porque el ancho del
halo depende de ella.

El inventario completo, entonces:

| Grupo | Cuántos | Cuáles |
|---|---|---|
| Tamaño y tiempo | 3 | `filas`, `cols`, `anios` |
| Regla 1 (microescala) | 5 | `b`, `d`, `C`, `N`, `M` |
| Reglas 2 y 3 (dispersión) | 4 | `gamma1`, `gamma2`, `phi`, `rho` |
| **Interruptores** | **4** | `inclusion`, `supervivencia_paper`, `schedule_dinamico`, `ps_saturado` |
| Semilla | 1 | `semilla` |

Dos nombres de la tabla que conviene fijar desde ya. La **microescala** es la
regla 1: el nacimiento y la muerte de escarabajos *dentro* de una celda, sin
mirar a las vecinas. La **dispersión** son las reglas 2 y 3: los escarabajos
salen de su celda y llegan a las de al lado. Las tres reglas se ven en detalle
en la pieza 4; acá sólo importa que cada grupo de parámetros pertenece a una de
las dos.

## Las tres ideas que hay que retener

### La grilla tiene un marco

El mapa de 50×50 se guarda en un arreglo más grande, con filas y columnas de
sobra alrededor. Ese marco sirve para dos cosas a la vez:

- En el borde del mapa son celdas con densidad 0 que reciben lo que emiten las
  celdas del borde y nunca lo devuelven: los escarabajos que salen del mapa se
  pierden. Es la **condición de frontera absorbente**.
- Entre procesadores son la copia de las filas del vecino: el **halo**.

Una **condición de frontera** es la regla que dice qué pasa en el borde del
dominio simulado; en el interior mandan las reglas del autómata. En la
literatura hay tres clásicas: la *absorbente* (lo que sale se pierde), la
*reflectante* (lo que llega al borde se devuelve hacia adentro) y la
*periódica* (el mapa se cierra sobre sí mismo, y lo que sale por un lado entra
por el opuesto). **Este proyecto usa sólo la absorbente**; las otras dos se
mencionan para contrastar. Es la única que tiene sentido acá: el mapa es un
recorte de un bosque más grande, y un escarabajo que sale de él no vuelve a
entrar. Con frontera periódica, uno que saliera por el borde este reaparecería
por el oeste, como si el bosque fuera un toro.

La regla no distingue un caso del otro, y por eso no hay ni un `if` de borde en
`reglas.c`.

```
            j →    0   1   2   3   4   5   6          ancho = cols + 2 = 7
                 ┌───┬───┬───┬───┬───┬───┬───┐
 i=0   halo      │ · │ h │ h │ h │ h │ h │ · │   fila global -2
 i=1   halo      │ · │ h │ h │ h │ h │ h │ · │   fila global -1
                 ├───┼───┼───┼───┼───┼───┼───┤
 i=2   fila 0    │ · │ ▓ │ ▓ │ ▓ │ ▓ │ ▓ │ · │   ← las filas propias:
 i=3   fila 1    │ · │ ▓ │ ▓ │ ▓ │ ▓ │ ▓ │ · │     lo único que este
 i=4   fila 2    │ · │ ▓ │ ▓ │ ▓ │ ▓ │ ▓ │ · │     procesador escribe
 i=5   fila 3    │ · │ ▓ │ ▓ │ ▓ │ ▓ │ ▓ │ · │
                 ├───┼───┼───┼───┼───┼───┼───┤
 i=6   halo      │ · │ h │ h │ h │ h │ h │ · │
 i=7   halo      │ · │ h │ h │ h │ h │ h │ · │
                 └───┴───┴───┴───┴───┴───┴───┘
                   ↑                       ↑
                   columnas de relleno, siempre 1 a cada lado
```

(Ejemplo con `filas = 4`, `cols = 5`, `halo = 2`.)

El marco es **asimétrico** —`halo` filas arriba y abajo, pero siempre *una*
columna a cada lado— porque el reparto entre procesadores es por franjas de
filas. Las columnas nunca cruzan de un procesador a otro, así que una columna
de relleno basta para siempre. Las filas necesitan tantas como profundo sea el
alcance del cálculo, y eso depende del diseño BSP.

### Hay dos sistemas de coordenadas

Las del mapa, $(k, c)$, son las que tienen sentido físico: la celda del bosque.
Las del arreglo, $(i, j)$, son las que usa el código:

$$i = k + \texttt{halo}, \qquad j = c + 1$$

Toda la aritmética de índices del proyecto es traducir entre estos dos. El `+1`
de la columna es la fuente del 90 % de los errores de índice en este tipo de
código.

### Los parámetros tienen una restricción física entre ellos

No son valores independientes entre sí. La microescala sortea **un solo número al azar
por paso** para decidir entre nacer, morir o nada. Para que eso sea una
partición válida, las dos probabilidades tienen que caber en 1. Esa es la única
regla que `params_validar` existe para defender, y `N` es el parámetro con el que
se cumple.

---

# Nivel bajo

## `include/params.h` — 59 líneas

```c
 9  #include <stdint.h>
```

Entra sólo por `uint64_t` de la línea 36. El **RNG** (*random number generator*,
el generador de números al azar del proyecto, pieza 3) necesita 64 bits
exactos, no "un entero grande": el hash que usa —**SplitMix64**— depende de que
el desbordamiento sea módulo $2^{64}$, y eso `uint64_t` lo garantiza y
`unsigned long` no, porque su tamaño cambia según el sistema.

```c
11  typedef struct {
13      int filas;
14      int cols;
15      int anios;
```

El tamaño del mapa y cuántos pasos macroscópicos. Un paso = un año: no hay
sub-pasos a este nivel, el tiempo fino vive dentro de la regla 1.

```c
18      double b;    /* natalidad (logística) */
19      double d;    /* mortalidad (lineal) */
20      int C;       /* capacidad de carga por celda */
21      int N;       /* momentos (pasos chicos) por año */
22      int M;       /* réplicas por celda */
```

Las cinco de la microescala. `C = 100` es cuántos escarabajos caben en una
celda, así que la densidad $\pi$ de una celda son $n/C$ escarabajos. `N = 100`
son los pasos en que se divide el año. `M = 20` son las cadenas
independientes que se corren y después se promedian.

Multiplicar `M × N` da **2000 números al azar por celda y por año**. Esa es la
cifra que aparece en las conclusiones del informe cuando dice que el problema
es intensivo en cómputo, y sale de estas dos líneas.

```c
25      double gamma1;   /* fracción del exceso sobre el promedio que emigra */
26      double gamma2;   /* fracción de los que emigran que sobrevive al viaje */
27      double phi;      /* supervivencia base al colonizar una celda vacía */
28      double rho;      /* supervivencia dependiente de la densidad */
```

Las cuatro de la dispersión. `gamma1` y `gamma2` son **dos pérdidas
distintas**: la primera decide *cuántos salen*, la segunda *cuántos llegan*.
`phi` y `rho` son los dos términos de $p_S$, el sorteo de si una celda recién
colonizada sobrevive.

```c
31      int inclusion;
32      int supervivencia_paper;
33      int schedule_dinamico;
34      int ps_saturado;
```

Los cuatro interruptores. Son `int` y no un `bool` de `<stdbool.h>` por dos
razones: `Params` se inicializa con el macro `PARAMS_POR_DEFECTO`, donde un
`int` se escribe `= 1` sin incluir nada; y `io.c` los imprime al JSON del
resumen con `%d`, así que quedan como `1` y `0` en el archivo de resultados.
Ninguno se usa como número: siempre aparecen en un `if`.

Vale entender por qué está cada uno:

- `inclusion` y `supervivencia_paper` permiten correr el modelo del paper o la
  variante propia **con el mismo binario**, que es lo que hace posible
  comparar.
- `schedule_dinamico` es puramente de rendimiento: cambia `static` por
  `dynamic` en el `for` de **OpenMP** —el mecanismo con el que el compilador
  reparte un bucle entre hebras— y de ahí sale el 43 % de mejora que reporta el
  informe en el caso desbalanceado. `static` parte las filas en trozos iguales
  de antemano; `dynamic` las va entregando a medida que cada hebra se
  desocupa.
- `ps_saturado` es una excepción de validación que sólo usa la calibración.

```c
36      uint64_t semilla;
37  } Params;
```

```c
40  #define PARAMS_POR_DEFECTO                                                 \
41      ((Params){ .filas = 50, .cols = 50, .anios = 30,                       \
42                 .b = 1.0, .d = 0.2, .C = 100, .N = 100, .M = 20,            \
43                 .gamma1 = 0.8, .gamma2 = 0.8, .phi = 1.0 / 3, .rho = 1.0/3, \
44                 .semilla = 12345,                                           \
45                 .inclusion = 1, .supervivencia_paper = 1, ...               \
46                 .ps_saturado = 0 })
```

Dos detalles de C que conviene notar:

- Es un **literal compuesto** `(Params){...}`, no una lista de inicialización,
  así que es una *expresión*: sirve tanto en `Params p = PARAMS_POR_DEFECTO;`
  como pasado directo a una función.
- Usa **inicializadores designados** (`.campo = valor`), por eso `.semilla`
  puede ir en la línea 44 aunque esté declarada en la 36, después de los
  interruptores. El orden del macro no tiene que coincidir con el del `struct`,
  y acá no coincide.

`1.0 / 3` y no `0.333`: el paper dice $\rho = 1/3$, y escribirlo como división
deja el `double` más cercano al tercio exacto.

```c
57  int params_validar(const Params *p);
```

`const Params *`: no modifica nada, sólo revisa. Lo llaman
[`src/cli.c:76`](../../src/cli.c), [`apps/calibrar.c:115`](../../apps/calibrar.c)
y siete aserciones de [`tests/test_modelo.c`](../../tests/test_modelo.c).

## `src/params.c` — 24 líneas

```c
 5  static int falla(const char *motivo)
 6  {
 7      fprintf(stderr, "parámetros inválidos: %s\n", motivo);
 8      return 1;
 9  }
```

`static` = invisible fuera de este archivo. El truco está en la línea 8:
devuelve el **código de error**, no `void`. Eso permite escribir
`return falla("...")` en una línea en vez de tres, y es lo que hace que la
función entera quepa en pantalla.

```c
13      if (p->filas < 1 || p->cols < 1 || p->anios < 1)
14          return falla("filas, cols y anios deben ser >= 1");
15      if (p->C < 1 || p->N < 1 || p->M < 1)
16          return falla("C, N y M deben ser >= 1");
```

Los enteros primero, porque las líneas siguientes dividen por `N` y si `N`
fuera 0 sería división por cero. **El orden de las comprobaciones no es
decorativo.**

```c
17      if (p->gamma1 < 0 || p->gamma1 > 1 || p->gamma2 < 0 || p->gamma2 > 1)
18          return falla("gamma1 y gamma2 deben estar en [0, 1]");
```

Son fracciones; fuera de $[0,1]$ crearían o destruirían escarabajos.

```c
19      if (p->phi < 0 || p->rho < 0 || (!p->ps_saturado && p->phi + p->rho > 1))
20          return falla("se necesita phi, rho >= 0 y phi + rho <= 1");
```

Acá está el interruptor en acción. Como

$$p_S = \varphi + \rho\,\frac{4}{\pi}\arctan(x)$$

y el arcotangente en $[0,1]$ da como mucho 1, el máximo de $p_S$ es
$\varphi + \rho$. Pedirlo $\le 1$ lo mantiene siendo una probabilidad.
`ps_saturado` levanta **sólo esa** condición: los negativos siguen prohibidos,
porque el `||` los revisa antes y por separado.

```c
21      if (p->b < 0 || p->d < 0 ||
22          p->b * p->C / (4.0 * p->N) + p->d * p->C / (double)p->N > 1)
23          return falla("b*C/(4N) + d*C/N debe ser <= 1 (aumentar N)");
```

**La línea importante del archivo.** La probabilidad de nacer es
$b\,n(1 - n/C)/N$, una parábola en $n$ con máximo en $n = C/2$, donde vale
$bC/(4N)$ — de ahí el 4. La de morir es $d\,n/N$, creciente, máxima en $n = C$,
donde vale $dC/N$. Si la **suma de las dos cotas** cabe en 1, entonces ningún
$n$ posible puede romperlo, aunque los dos máximos ocurran en $n$ distintos. Es
una cota conservadora a propósito.

El `4.0` y el `(double)` no son adorno: fuerzan aritmética de punto flotante.
Si alguien cambiara `C` o `N` por enteros en una expresión sin esos casts,
`p->C / p->N` sería división entera y la comprobación pasaría cuando no debe.

Con los valores del paper: $1 \cdot 100/400 = 0{,}25$ más
$0{,}2 \cdot 100/100 = 0{,}2$, total **0,45**. Holgado.

El paréntesis final del mensaje —"aumentar N"— es el consejo correcto: `N`
aparece dividiendo en los dos términos, así que subirlo siempre arregla el
problema.

```c
23      return 0;
```

**Convención de retorno:** devuelve `1` al fallar, no `-1`. Por eso `cli.c:76`
tiene que traducir: `return params_validar(p) ? -1 : 0;`.

## `include/grilla.h` — 44 líneas

```c
21  typedef struct {
22      int filas;    /* filas propias (sin contar halo) */
23      int cols;     /* columnas del mapa (sin contar relleno) */
24      int halo;     /* filas de relleno arriba y abajo */
25      int ancho;    /* cols + 2 */
26      double *v;
27  } Grilla;
```

`ancho` es redundante: siempre vale `cols + 2`. Está guardado para que `IDX` no
tenga que sumar en cada acceso, y se usa millones de veces por año.

Los comentarios de las líneas 22 y 23 importan: **`filas` no cuenta el halo,
`cols` no cuenta el relleno**. Esa asimetría de nombres es deliberada y es la
causa de que el código diga `i < halo + filas` para las filas pero `j <= cols`
para las columnas.

```c
30  #define IDX(g, i, j) ((size_t)(i) * (size_t)(g)->ancho + (size_t)(j))
```

La línea más usada del proyecto. Tres cosas:

- Cada argumento va entre paréntesis —`(i)`, no `i`— para que
  `IDX(g, a+1, b)` no se convierta en `a + 1*ancho`.
- Los casts a `size_t` van **antes** de multiplicar. Si fuera
  `(size_t)(i * g->ancho)`, la multiplicación ocurriría en `int` y desbordaría
  pasadas las 46 000 filas. Así, la multiplicación ya es de 64 bits.
- El resultado es un índice, no un puntero, así que se escribe
  `g->v[IDX(g, i, j)]`.

```c
33  int grilla_crear(Grilla *g, int filas, int cols, int halo);
36  void grilla_liberar(Grilla *g);
39  void grilla_intercambiar(Grilla *a, Grilla *b);
42  void grilla_copiar(Grilla *dst, const Grilla *src);
```

Son sólo cuatro operaciones: no hay *getters* ni *setters*, se accede con
`IDX` directo.

El **doble buffer** que aparece en `grilla_intercambiar` es la técnica de tener
**dos copias del mapa**: se lee de la del año $t$ y se escribe en la del año
$t+1$, y al terminar el año se cambian los papeles. Sin eso, una celda podría
leer a una vecina que ya fue actualizada y el resultado dependería del orden en
que se recorren las celdas.

> **Dato para la presentación:** `grilla_copiar` no la llama nadie. Quedó del
> esqueleto; el doble buffer se resolvió intercambiando punteros, así que nunca
> hizo falta copiar. Son cinco líneas de código muerto.

## `src/grilla.c` — 33 líneas

```c
 6  int grilla_crear(Grilla *g, int filas, int cols, int halo)
 7  {
 8      g->filas = filas;
 9      g->cols = cols;
10      g->halo = halo;
11      g->ancho = cols + 2;
12      g->v = calloc((size_t)(filas + 2 * halo) * (size_t)g->ancho, sizeof(double));
13      return g->v ? 0 : -1;
14  }
```

Línea 11: el `+2` es una columna a cada lado, fijo para siempre. Línea 12:
`(filas + 2*halo)` filas en total, `halo` arriba y `halo` abajo.

**`calloc` y no `malloc`, y eso es semántico, no higiene.** `calloc` deja todo
en cero, y el cero significa dos cosas que el modelo necesita: bosque sin
escarabajos, y celdas auxiliares absorbentes en el borde. Si fuera `malloc`, el
marco tendría basura y la frontera absorbente no existiría.

Línea 13: devuelve `0` o `-1`, convención **opuesta** a `params_validar`. Son
dos convenciones distintas conviviendo en el mismo proyecto; vale saberlo antes
de que los confunda.

```c
16  void grilla_liberar(Grilla *g)
17  {
18      free(g->v);
19      g->v = NULL;
20  }
```

Línea 19 es la que importa: dejar el puntero en `NULL` hace que llamarla dos
veces sea seguro, porque `free(NULL)` es legal en C. Por eso `simular()` puede
liberar las cinco grillas en su `goto fin` sin saber cuáles llegaron a crearse.

```c
22  void grilla_intercambiar(Grilla *a, Grilla *b)
23  {
24      Grilla t = *a;
25      *a = *b;
26      *b = t;
27  }
```

El doble buffer entero, en tres líneas. **Intercambia las estructuras, no los
datos**: son 40 bytes movidos en vez de los megabytes del mapa. Y como viaja el
`struct` completo, `filas`, `cols`, `halo` y `ancho` se van con su `v`, así que
nunca queda un puntero emparejado con las dimensiones equivocadas.

```c
29  void grilla_copiar(Grilla *dst, const Grilla *src)
30  {
31      memcpy(dst->v, src->v,
32             (size_t)(src->filas + 2 * src->halo) * (size_t)src->ancho * sizeof(double));
33  }
```

Usa las dimensiones de `src` para copiar sobre `dst`: si no coincidieran,
escribiría fuera. El encabezado lo declara como precondición ("mismas
dimensiones") y no lo comprueba. Como no la llama nadie, nunca pasó nada.

### Cuánta memoria es

Cinco grillas vivas a la vez (`P`, `I`, `E`, `S`, `Pn`):

| Mapa | Una grilla | Las cinco |
|---|---|---|
| 50 × 50, halo 2 | 54 × 52 = 2808 doubles ≈ 22 KB | ≈ 110 KB |
| 512 × 512, halo 2 | 516 × 514 ≈ 2,1 MB | ≈ 10,5 MB |

Con 512×512 ya no cabe en caché L2, y por eso el problema termina siendo
intensivo en cómputo y no en memoria, como concluye el informe.

De paso: `I` guarda unos y ceros en `double`, ocho veces más memoria de la
necesaria, a cambio de que todas las grillas sean del mismo tipo y las reglas
se escriban igual. Es un intercambio consciente, no un descuido.

---

# El puente

| Idea del nivel alto | Dónde está exactamente |
|---|---|
| El mapa vive en un arreglo plano | `grilla.c:12`, un solo `calloc` |
| El marco sirve para dos cosas | `grilla.c:11` (columnas) y `grilla.c:12` (filas) |
| El borde se traga a los escarabajos | `grilla.c:12`, el hecho de que sea `calloc` |
| $i = k + \texttt{halo}$, $j = c + 1$ | `grilla.h:7` lo documenta, `grilla.h:30` lo ejecuta |
| El ancho del halo depende del diseño | **no está acá**: es `halo_necesario()`, en `simulacion.c:19` |
| Doble buffer | `grilla.c:22-27` |
| 2000 sorteos por celda y año | `params.h:21-22`, `M × N` |
| Las probabilidades tienen que caber en 1 | `params.c:21` |
| Correr el paper o nuestra variante | `params.h:31-32` |

Lo único del nivel alto que **no** está en estos archivos es el ancho del halo:
`grilla_crear` recibe `halo` como argumento y no opina. Quien decide es
`halo_necesario(p, diseno)`, y aparece en la pieza 5.

---

## Para la pieza 2

Hay que llevarse una sola cosa: **la columna del arreglo es $j = c + 1$**. La
vecindad hexagonal depende de si la columna *del mapa* es par o impar, así que
se calcula con $(j - 1)$. Ese $-1$ es el centro de todo `hexgrid.h`.
