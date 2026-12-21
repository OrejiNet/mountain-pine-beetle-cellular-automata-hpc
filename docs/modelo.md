# El modelo

Basado en **Liu & Estep (2025)**, *A multiscale stochastic cellular automata model for dispersion of mountain pine beetles*, Royal Society Open Science 12: 241934. DOI [10.1098/rsos.241934](https://doi.org/10.1098/rsos.241934). Código de los autores: <https://github.com/Irene-liu-724/MPB-Infestation>.

## Qué representa cada celda

Cada **celda** (*cell* en el paper) es un trozo de bosque que puede tener un árbol o muchos; en la calibración del paper mide unos 1,8 km por lado. Ojo: en el paper *patch* se usa para las **manchas** de infestación, no para las celdas. Su estado es la **densidad de escarabajos** $\pi_{ij}(t) \in [0, 1]$: 0 es sin escarabajos y 1 es la capacidad máxima. La grilla es **hexagonal**: cada celda tiene 6 vecinos, y la vecindad completa son 7 celdas (ella más sus vecinos).

## Un paso de tiempo (un año)

Notación: $V(x)$ es la vecindad de 7 celdas de $x$ (ella y sus 6 vecinas) e $I(x) \in \{0,1\}$ indica si $x$ participa en la dispersión ese año.

### 1. Microescala: nacimiento y muerte

Cada celda corre $M$ réplicas de $N$ pasos ($\Delta\tau = 1/N$) desde $X(0) = \operatorname{round}(\pi_{ij} C)$. En cada paso se sortea un único $u \sim U(0,1)$:

$$P(n \to n+1) = b\,n\left(1 - \frac{n}{C}\right)\Delta\tau \qquad P(n \to n-1) = d\,n\,\Delta\tau$$

(nace si $u < P(n\to n+1)$; muere si $u < P(n\to n+1) + P(n\to n-1)$) y al final

$$\pi_{ij} \leftarrow \frac{1}{M}\sum_{\ell=1}^{M}\frac{X_\ell(1)}{C}$$

El equilibrio de la logística con muerte lineal es $\pi^* = 1 - d/b = 0.8$.

### 2. Inclusión

Como en el paper (ec. 2.1), con $w$ = vecinas afectadas ($\pi > 0$), más 1 si la celda está afectada, y $d_{\max}$ = máxima diferencia de densidad con sus 6 vecinas:

$$p_I = \frac{w}{1+w}\,d_{\max}, \qquad I(x) \sim \text{Bernoulli}(p_I)$$

Se puede apagar (`--sin-inclusion`: todas participan).

### 3. Emisión

Para cada celda incluida, con $m$ = número de incluidas en $V(x)$ y $\bar\pi$ = media de $\pi$ sobre ellas:

$$e_x = \gamma_1(\pi_x - \bar\pi_x) \text{ si } \pi_x > 0 \text{ y } \pi_x \ge \bar\pi_x, \qquad s_x = \frac{\gamma_2\, e_x}{m}$$

$s_x$ es lo que $x$ entrega a **cada** incluida de su vecindad (también a sí misma): lo emitido se reparte en partes iguales y llega sólo la fracción $\gamma_2$.

### 4. Actualización

Cada celda junta lo que le llega (forma *gather*): $\ell_x = I(x)\sum_{k \in V(x)} s_k$.

- **Contribuyente** ($e_x > 0$): $\pi_x \leftarrow \pi_x - e_x + \ell_x$.
- **No contribuyente que recibe** ($\ell_x > 0$): se sortea la supervivencia de la dispersión (ec. 2.3 del paper)
  $$p_S = \varphi + \rho\,\frac{4}{\pi}\arctan(\pi_x + \ell_x), \qquad \varphi + \rho \le 1$$
  Si sale, $\pi_x \leftarrow \pi_x + \ell_x$; si no, $\pi_x \leftarrow 0$ (aunque estuviera infestada, como en el paper).
- **Resto:** sin cambio. Al final, $\pi_x \leftarrow \min(\pi_x, 1)$.

### Fronteras

Absorbentes: los escarabajos que salen del mapa se pierden. Fuera del mapa hay celdas auxiliares con densidad 0, siempre incluidas, que reciben su parte de las celdas del borde pero nunca emiten. En el código son las filas y columnas de relleno de los arreglos.

## Parámetros (Tabla 2 del paper)

| Parámetro | Valor | Significado |
|---|---|---|
| `b` | 1.0 | natalidad |
| `d` | 0.2 | mortalidad |
| `C` | 100 | capacidad de carga por celda |
| `N` | 100 | pasos microscópicos por año |
| `M` | 20 | réplicas por celda |
| `gamma1` | 0.8 | fracción del exceso que se dispersa |
| `gamma2` | 0.8 | fracción de dispersores que sobrevive al viaje |
| `phi` | 1/3 | supervivencia base |
| `rho` | 1/3 | supervivencia dependiente de la densidad |

## Decisiones tomadas

1. **Vecindad local de 7 celdas.** El paper calcula la media sobre "vecindades de interacción": grupos de celdas infestadas separadas por hasta dos celdas vacías, que pueden cruzar todo el mapa. Con la vecindad local el autómata es un *stencil* y se paraleliza con halos. Es la principal diferencia con el paper.
2. **Inclusión estocástica: sí**, con la fórmula del paper calculada localmente (opción `--sin-inclusion` para apagarla). Consecuencia: el halo de $\pi$ necesita una fila más (ver `paralelizacion.md`).
3. **Supervivencia como en el paper:** se sortea para toda no contribuyente que recibe, y si falla queda en 0. Opción `--supervivencia nuevas` para sortear sólo en celdas vacías.
4. **Fórmula de $p_S$ con el factor $4/\pi$** del paper (así $p_S \in [\varphi, \varphi+\rho]$), evaluada en la densidad que tendría la celda tras recibir (como en el ejemplo de la §2.1.8 del paper).
5. **Redondeo:** $X(0) = \operatorname{round}(\pi C)$.
6. **Sin estacionalidad** (el paper no la usa en las simulaciones de la Tabla 2).

## Calibración con datos reales

Se calibran γ₁ y φ como en la §4.3.2 del paper, con la inversión consistente con los datos (cociente de densidades) que usa el código de los autores a través de BET (`calculateR.invert_to_kde`).

- **Datos:** ScienceBase (<https://www.sciencebase.gov/catalog/item/560312d0e4b03bc34f5449aa>) no respondió desde nuestra máquina, así que se digitaliza la grilla 30×30 que procesaron los autores (panel derecho de la figura 26, CC BY 4.0) con `scripts/datos_fig26.py` → `datos/fig26_observado.csv` (260 celdas afectadas). Ruido del paper: N(0; 0,2²) en celdas afectadas y N(0; 0,6²) en sus vecinas.
- **Estadísticas:** celdas afectadas, densidad media y complejidad = (6·Na − Σ vecinas afectadas)/Na (`src/patron.c`).
- **Simulaciones:** `build/calibrar`, 1000 muestras uniformes (γ₁ ∈ [0,6; 1], φ ∈ [1/6; 5/6], dominio del código de los autores) × 50 réplicas, foco de 7 celdas en el centroide del patrón, 70 años (elegidos con pilotos: con 30 años el foco no alcanza el tamaño observado). φ + ρ > 1 se permite sólo aquí (`ps_saturado`).
- **Inversión:** `scripts/calibracion.py`; todo se reproduce con `scripts/calibracion.sh`. Resultado: γ₁ no queda determinado y φ sí, condicional a la edad supuesta de la infestación (ver la sección de calibración del informe).

## Limitaciones conocidas

- **La microescala no anula las densidades bajo medio escarabajo** (`src/reglas.c`). Con $X(0) = \operatorname{round}(\pi C) = 0$ el modelo devuelve $\pi = 0$, pero el código deja la celda como está. Para $\pi = 0$ exacto da lo mismo; para $0 < \pi < 1/(2C)$ la celda queda con una densidad que no corresponde a ningún número entero de escarabajos y que ya no vuelve a cero: sigue contando como infestada en `src/patron.c` y en las series, y altera el $w$ y el $d_{\max}$ de la inclusión de sus vecinas. Medido: ninguna celda así en las corridas de rendimiento (50×50, foco central y uniforme) y hasta 4 simultáneas sobre 652 afectadas en la calibración ($\varphi = 5/6$), con 1 sobreviviendo al año 70. El arreglo es una línea (`*x = 0.0` antes del `continue`), pero cambia las cifras de la calibración ya medidas, así que queda anotado en vez de aplicado.
