# Notas de la segunda presentación

Una sección por diapositiva, con el mismo número y título.

- **Qué decir:** lo que se cuenta en voz alta.
- **Detalle:** lo que la diapositiva no muestra, para ampliar si hace falta.
- **Si preguntan:** respuestas cortas a las preguntas más probables.

Para avanzar: flechas o espacio. Para saltar a otra diapositiva: escribir su número y Enter, hacer clic en un tramo de la barra de abajo, o hacer clic en el número, que abre el índice.

## Cifras a mano

| Qué | Cuánto |
|---|---|
| Problema de las mediciones | 256 × 256 celdas, 200 años, todo el bosque infestado |
| Máquina | Intel i9-11900K: 8 núcleos, 16 hebras |
| Versión secuencial | 55,4 s en Windows · 54,3 s en Ubuntu |
| OpenMP con 8 hebras | 7,5 s · speedup 7,42× · eficiencia 0,93 |
| Procesos × hebras, 16 en total | 7,0 a 7,1 s · speedup de 7,6× a 7,8× |
| G y L con 8 procesos | 4,4 ns por dato · 7,5 µs por barrera |
| Diseño A contra diseño B (16 procesos, 50 años) | 1,82 s contra 2,45 s |
| Calibración | 50 000 simulaciones en 3 min 37 s · φ = 0,57, entre 0,52 y 0,62 |

## 1. Escarabajo del pino de montaña

**Qué decir.** Presentamos un autómata celular que simula cómo avanza la plaga del escarabajo del pino de montaña, y cómo lo paralelizamos con BSP y OpenMP. Primero vemos el problema y las reglas; después, la paralelización; al final, los resultados.

## 2. El sistema: una plaga que avanza por el bosque

**Qué decir.** El escarabajo del pino de montaña coloniza los pinos, los mata y pasa a los árboles cercanos. En Columbia Británica, en los años 90 y 2000, afectó más de 18 millones de hectáreas y mató cerca del 53 % del pino comercial. Nos interesa dónde y qué tan rápido avanza. Lo modelamos con un autómata celular: una grilla en que cada celda cambia según su estado y el de sus vecinas. Es estocástico porque los cambios se deciden con sorteos.

**Detalle.**

- El 53 % es del volumen de pino comercial, contado hasta 2012 (Natural Resources Canada).
- El modelo es de Liu y Estep (2025), *Royal Society Open Science*. Trabaja en dos escalas: dentro de cada celda y entre celdas. Los autores publicaron su código y lo calibraron con una imagen aérea real.
- En la figura, los pinos rojizos están muertos. Así se distinguen también en las fotos aéreas.

**Si preguntan.**

- *¿Por qué un autómata celular?* Porque el avance depende sobre todo de lo que pasa cerca de cada lugar del bosque, y eso es lo que describe un autómata: reglas locales, iguales para todas las celdas.

## 3. El mapa, la grilla y el hexágono

**Qué decir.** El estado del modelo es un mapa con una densidad entre 0 y 1 por celda. Las celdas son hexágonos porque así las seis vecinas quedan a la misma distancia. En memoria es un arreglo común de filas y columnas, y la paridad de la columna dice cuáles seis posiciones son vecinas. Cuando el mapa se reparte entre procesos, cada uno guarda una copia de las filas de su vecino: eso es el halo.

**Detalle.**

- Las columnas impares están bajadas media celda (disposición *odd-q*). Eso no se guarda: sólo cambia cuáles posiciones son vecinas.
- Alrededor del mapa hay celdas de relleno que no son bosque y valen 0. Lo que sale del mapa se pierde (frontera absorbente), y las reglas no necesitan ningún `if` para el borde.
- El halo tiene de 1 a 3 filas, según el diseño. Las columnas de relleno son siempre 1 por lado.
- Dos tests verifican las 6 vecinas y que la relación sea simétrica: si A es vecina de B, B es vecina de A.

**Si preguntan.**

- *¿Por qué no cuadrados?* Con 8 vecinas, las diagonales quedan a √2 de distancia y la plaga avanzaría más rápido en diagonal.

## 4. Regla 1 · microescala: crecer dentro de la celda

**Qué decir.** Durante el año, dentro de cada celda nacen y mueren escarabajos, sin mirar a las vecinas. Primero la densidad se pasa a número de escarabajos: en una celda caben 100, así que 0,3 son 30. El año se divide en 100 pasos, y en cada uno un sorteo decide si nace uno, muere uno o no pasa nada. Como es al azar, se repite 20 veces y se promedia. Son 2000 sorteos por celda y año: lo más caro del programa.

**Detalle.**

- C es la capacidad de carga: el máximo de escarabajos que sostiene la celda. Se parte de X(0) = round(π · C).
- En cada paso, la probabilidad de que nazca uno es b·n·(1 − n/C)/N, y la de que muera uno, d·n/N. Los valores son b = 1, d = 0,2 y N = 100.
- Con 30 escarabajos: nace 21 %, muere 6 %, no pasa nada 73 %.
- Con 80, nacer y morir son igual de probables (16 % cada uno). Por eso la curva se estabiliza ahí. En general, el equilibrio es C·(1 − d/b).
- El gráfico se calcula en el momento. El botón «Simular otra vez» muestra otras 20 réplicas.

**Si preguntan.**

- *¿De dónde salen esos valores?* De la tabla 2 del artículo.
- *¿Una celda vacía puede llenarse sola?* No: con 0 escarabajos no nace ninguno. Sólo la coloniza la regla 3.
- *¿Para qué 20 réplicas?* Para que el resultado del año no dependa de una sola secuencia de sorteos.

## 5. Regla 2 · dispersión: participar y emitir

**Qué decir.** Primero, un sorteo decide si la celda participa este año en la dispersión. Es más probable si tiene más vecinas con escarabajos y si la diferencia de densidad es grande. Si participa y supera el promedio de las que participan a su alrededor, emite el 80 % del exceso. En el ejemplo, la celda tiene 90 escarabajos y el promedio es 36. El exceso es 54, y emigran 43. Quedan 47.

**Detalle.**

- *w* cuenta las celdas con escarabajos entre las 7. En el ejemplo son 6, así que p_I = 6/7 × 0,9 = 0,77.
- d_máx es la mayor diferencia de densidad con una vecina. En el ejemplo es 0,9, contra la vecina vacía.
- La celda que no participa no emite ni recibe.
- La idea biológica es la presión por hacinamiento: se van de donde hay más hacia donde hay menos.
- El botón «Ver de nuevo» repite la animación.

**Si preguntan.**

- *¿Por qué el promedio usa sólo la celda y sus 6 vecinas?* Es nuestro cambio al modelo original (diapositiva 7). Así, cada proceso necesita sólo unas pocas filas de su vecino.

## 6. Regla 3 · dispersión: llegar y sobrevivir

**Qué decir.** Los 43 escarabajos se reparten por igual entre las siete celdas que participan, incluida la propia: unos 6 a cada una. En el viaje llega el 80 %, unos 5. La celda que recibe sin haber emitido sortea si sobrevive: la vacía tiene 35 % de probabilidad y la que tiene 20, 44 %. Si pierde, queda en 0. La que emitió no sortea: resta lo que emitió y suma lo que le llega.

**Detalle.**

- p_S = φ + ρ·(4/π)·arctan(densidad + llegada), con φ = ρ = 1/3. El π de 4/π es el número 3,14, no la densidad.
- Con esa fórmula, la probabilidad va de 1/3, si casi no hay escarabajos, a 2/3, si la celda está llena.
- La celda del ejemplo queda con 90 − 43 + 5 = 52, más lo que le manden sus vecinas.
- Cada celda suma lo que le llega de las demás (*gather*). Si pasa de 1, queda en 1.

**Si preguntan.**

- *¿Una celda infestada puede quedar en 0?* Sí. Si recibe sin haber emitido y pierde el sorteo, queda vacía. Así lo define el artículo.

## 7. Las tres reglas juntas: el autómata funcionando

**Qué decir.** Cada año se aplican las tres reglas, en orden. Como hay sorteos, cada corrida es un futuro posible; la que se ve se está calculando ahora, en el navegador. Nuestro cambio principal al modelo original es que el promedio de la regla 2 usa sólo la celda y sus seis vecinas. Así se puede paralelizar con halos.

**Detalle.**

- En el modelo original, el promedio se toma sobre un grupo de celdas infestadas cercanas, separadas por hasta dos celdas vacías. Ese grupo puede cruzar todo el mapa, así que no hay ancho de halo que alcance.
- En el navegador corre con 4 réplicas en vez de 20, para que sea fluida.
- En el costo BSP (diapositiva 16), la regla 1 es w_micro, y las reglas 2 y 3 son w_disp.

**Si preguntan.**

- *¿Cuánto cambia el resultado con la vecindad local?* La plaga avanza más lento. Se nota en la calibración: hace falta más supervivencia que en el artículo (φ = 0,57 en vez de 1/3). Medir la diferencia de velocidad es trabajo futuro.
- *¿Influye la estación o el clima?* Todavía no: las tasas de natalidad y mortalidad son las mismas todos los años (diapositiva 22).

## 8. Evolución real: 60 años con nuestro programa

**Qué decir.** Esto ya no lo calcula el navegador: cada cuadro es la salida de nuestro programa en C. Parte de un foco al centro del mapa. A los 30 años hay 21 celdas infestadas y a los 60, 80. Los huecos son celdas que recibieron escarabajos y perdieron el sorteo de supervivencia.

**Detalle.**

- El mapa es de 60 × 60. Se muestran las 13 × 14 celdas del centro, porque fuera no hubo plaga.
- Usa los parámetros del artículo (γ₁ = γ₂ = 0,8 y φ = ρ = 1/3) y la semilla 12345.
- Corrimos el programa con 1, 2, …, 60 años. Como el azar depende sólo de la semilla, el año y la celda, la corrida de *k* años es exactamente el año *k* de la de 60.
- El año 60 es idéntico, bit a bit, a `resultados/mapa60/final.csv`.

**Si preguntan.**

- *¿Por qué la plaga parte del centro?* Lo elegimos nosotros: no es una regla del modelo. Desde ahí tiene el mismo espacio hacia todos lados y no toca el borde, ni en los 200 años de la diapositiva siguiente. Cerca de la orilla, lo que sale del mapa se perdería y cambiaría el resultado. En otras corridas partimos distinto: con todo el bosque infestado para medir los tiempos, con un disco en el centro para el desbalance y desde el centro de la plaga real para la calibración.
- *¿Por qué la curva a veces baja?* Porque una celda infestada puede perder el sorteo de supervivencia y quedar en 0.

## 9. La plaga en vivo: 200 años con 4 procesos y 2 hebras

**Qué decir.** Así lo dibuja el programa en la terminal mientras simula. Cada árbol es una celda, y cada franja, de P0 a P3, la calcula un proceso con 2 hebras. La plaga cruza de una franja a otra gracias a los halos. A los 200 años hay 934 celdas infestadas. El cálculo completo dura 0,15 segundos; aquí va lento para poder verlo.

**Detalle.**

- El mapa es de 60 × 60, con 15 filas por proceso. Se ve el centro, de 44 × 44.
- Para correrlo en Ubuntu: `bash scripts/vivo.sh 4 2`. Las instrucciones están en `docs/vista-en-vivo.md`.
- La misma corrida se puede ver en 3D en `docs/presentacion/bosque-3d.html`.

**Si preguntan.**

- *¿Es una animación hecha aparte?* No. Son los datos de una corrida real, guardados año por año.
- *Si son franjas de filas, ¿por qué se ven verticales?* Porque la terminal dibuja el mapa girado: cada línea de texto es una columna del mapa.
- *¿Cambia el resultado con otra cantidad de procesos?* No: es idéntico, bit a bit.

## 10. Por qué se puede paralelizar: es un stencil

**Qué decir.** El valor nuevo de cada celda sale de la misma fórmula, aplicada a la celda y a un conjunto fijo de vecinas cercanas, con los valores del año anterior. Eso es un stencil. Ninguna celda espera el valor nuevo de otra, así que todas se pueden calcular a la vez. Hay que cuidar cuatro cosas: leer un mapa y escribir en otro, que cada celda sume lo que le llega, que el azar no dependa de quién calcula, y que cada proceso tenga las filas de su vecino.

**Detalle.**

- **Doble buffer.** Se guardan dos copias del mapa y al final del año se intercambian. Con una sola, una celda podría leer a una vecina ya actualizada: una condición de carrera.
- **Gather.** Si cada celda escribiera en sus vecinas, dos hebras podrían escribir en la misma celda y harían falta candados. Al sumar lo que llega, cada hebra escribe sólo en las suyas.
- **Azar por celda.** Con un generador compartido, los números de cada celda dependerían de qué hebra los pide primero. Aquí cada número es un *hash* (una función que mezcla sus datos de entrada) de la semilla, el año, la celda y el sorteo. La misma celda recibe siempre los mismos.
- **Halo.** En el borde del mapa, el relleno vale 0. Entre procesos, guarda la copia de las filas vecinas.

**Si preguntan.**

- *Si cada celda mira sólo a sus 6 vecinas, ¿por qué el diseño B necesita 3 filas de halo?* Porque eso vale para cada regla por separado. En un año se encadenan tres lecturas de las vecinas: para sortear quién participa, para calcular lo que se emite y para sumar lo que llega. La influencia alcanza hasta 3 celdas. Sigue siendo un conjunto fijo y cercano.

## 11. Paralelización híbrida: BSP entre procesos, OpenMP dentro

**Qué decir.** Usamos dos niveles. Entre procesos, BSP: cada proceso tiene su propia memoria y una franja de filas, y todos avanzan en superpasos, que son calcular, enviar datos y esperar en una barrera. Dentro de cada proceso, OpenMP: las hebras comparten la memoria y se reparten las filas. La figura muestra 4 procesos con 2 hebras cada uno.

**Detalle.**

- Al final de un superpaso, cada proceso envía sus filas de borde con `bsp_send`. Después de `bsp_sync`, las lee con `bsp_qsize`, `bsp_get_tag` y `bsp_move`. La biblioteca es BSPonMPI.
- En OpenMP, cada regla es un `#pragma omp parallel for` sobre las filas.
- Medimos todas las combinaciones de procesos × hebras hasta 16, y además 4 × 8.

**Si preguntan.**

- *¿Por qué híbrido, si todo corre en una máquina?* Porque el mismo programa sirve en un clúster: procesos entre máquinas y hebras dentro de cada una. En una sola máquina, los dos niveles rinden igual (diapositiva 17).
- *¿Por qué franjas de filas y no bloques?* Cada proceso habla con dos vecinos como máximo, y sus filas están contiguas en memoria. Con bloques habría menos borde, pero más vecinos y columnas que no están contiguas. Como comunicar toma menos del 0,1 % del tiempo, aquí no habría casi nada que ganar.

## 12. Flujo de un año: qué corre en paralelo y dónde se sincroniza

**Qué decir.** Esto es lo que hace cada proceso en un año, en el diseño A. Primero la microescala, que no necesita a los vecinos. Se envían filas del mapa y se espera en la primera barrera. Con esos datos se sortea qué celdas participan y se calcula lo que emiten. Se envía lo emitido, viene la segunda barrera, y cada celda suma lo que le llega. Al final se intercambian los dos mapas.

**Detalle.**

- Cada barrera va justo antes de la primera regla que lee algo del vecino: la inclusión lee su mapa (P) y la actualización lee lo que emitió (S).
- Las llamadas `bsp_*` van entre las cajas, nunca dentro de una región paralela.
- P ↔ Pn intercambia punteros, no datos.

**Si preguntan.**

- *¿Qué es inc?* Vale 1 si está activa la inclusión, que es el sorteo de la regla 2, y 0 si no. Para calcular lo que emite, una celda del borde necesita saber si su vecina del halo participa, y eso depende de las vecinas de esa vecina: una fila más allá. Con inclusión se envían 2 filas del mapa; sin ella, 1.
- *¿Por qué no hay barrera al cerrar el año?* Porque el año siguiente empieza con la microescala, que sólo lee las celdas propias.

## 13. Pseudocódigo: un año en BSP + OpenMP

**Qué decir.** A la izquierda, el diseño A: dos superpasos y dos barreras por año. A la derecha, el diseño B: recibe más filas al principio, recalcula por su cuenta las del vecino y se ahorra la segunda barrera. Los dos envían la misma cantidad de datos.

**Detalle.**

- Cada proceso envía (4 + 2·inc)·n números por año en los dos diseños, con *n* columnas en el mapa.
- B recalcula hasta 2·(2 + inc) filas que son de otros procesos: 6, con inclusión.
- «Filas propias ± 1» son las propias más una a cada lado.

**Si preguntan.**

- *¿Cómo pueden dos procesos calcular la misma celda y obtener lo mismo?* Porque el azar depende sólo de la semilla, el año y la celda. Sin eso, el diseño B no sería posible.

## 14. Implementación: tres versiones, un mismo resultado

**Qué decir.** Es un solo programa en C. Con una hebra es la versión secuencial y con varias, la OpenMP. Con BSP, el mapa se reparte entre procesos, y las dos cosas juntas son la versión híbrida. Para comprobar que paralelizar no cambia el resultado, los tests comparan cada mapa final con el secuencial: son idénticos, bit a bit. Y si a propósito enviamos una fila de halo menos, el test falla. Así sabemos que detecta errores.

**Detalle.**

- Los tests comparan con `memcmp` el mapa final y las series de todos los años. Se corren con `make test` y `make test-bsp`.
- OpenMP se prueba con 1 y 4 hebras, con reparto fijo y dinámico, y con 8 hebras sobre un mapa de 3 filas. BSP, con 1, 2 y 3 procesos, diseños A y B, con y sin inclusión. La híbrida, con 2 procesos de 2 hebras.
- Durante el desarrollo, el test encontró un error real en el diseño B: una fila del halo quedaba sin calcular.
- **Desviación conocida.** La microescala se salta las celdas cuyo número de escarabajos redondea a 0, en vez de dejarlas en 0. Una celda con densidad entre 0 y 1/(2C) = 0,005 conserva ese valor y sigue contando como infestada. No ocurre en las corridas de rendimiento. En la calibración son hasta 4 celdas, menos del 1 % de las afectadas. Está documentada en el informe.

**Si preguntan.**

- *¿Cómo son idénticos, si hay azar?* Porque cada número se calcula a partir de la semilla, el año, la celda y el sorteo, y no sale de un generador compartido. No importa qué proceso o hebra lo pida, ni en qué orden.

## 15. Pseudocódigo: lo que calcula cada celda en un año

**Qué decir.** Son las mismas tres reglas, ahora como código y vistas desde una sola celda. En la regla 1, 20 réplicas de 100 sorteos. En la regla 2, primero se sortea si participa y después se calcula lo que emite. En la regla 3 se suma lo que llega, y la que no emitió sortea si sobrevive.

**Detalle.** Versión completa, con todos los casos. El código está en `src/reglas.c`, y `azar(…)` es el *hash* SplitMix64 de `src/rng.c`.

```
── microescala ──
en paralelo, cada celda x:
    n0 = round(π[x] · C)
    si n0 = 0: se salta la celda
    para r = 1 … M:                      ▸ réplicas
        n = n0
        para k = 1 … N:
            u = azar(semilla, año, x, r·N+k)
            si u < nace(n):              n = n + 1
            si no, si u < cambia(n):     n = n − 1
        suma = suma + n
    π[x] = suma / (M · C)
    nace(n) = b·n(1 − n/C)/N,  cambia(n) = nace(n) + d·n/N

── inclusión ──
en paralelo, cada celda x:
    w    = celdas con π > 0 en V(x)
    dmax = mayor |π[x] − π[vecina]|
    I[x] = azar(semilla, año, x, M·N) < w/(1+w)·dmax

── emisión ──
en paralelo, cada celda x con I[x] = 1 y π[x] > 0:
    m     = incluidas en V(x), contando x
    media = promedio de π sobre esas m
    si π[x] ≥ media:
        E[x] = γ1 · (π[x] − media)
        S[x] = γ2 · E[x] / m             ▸ a cada incluida

── actualización ──
en paralelo, cada celda x:
    llegada = I[x] ? S[x] + S de las 6 vecinas : 0
    si E[x] > 0:  Pn[x] = π[x] − E[x] + llegada
    si no, si llegada > 0:
        Pn[x] = π[x] + llegada
        si azar(semilla, año, x, M·N+1) ≥ pS(Pn[x]):  Pn[x] = 0
    Pn[x] = min(Pn[x], 1)
```

## 16. Costo de cada superpaso: w + h·G + L

**Qué decir.** El modelo BSP estima cuánto dura un superpaso sumando tres partes: lo que calcula el proceso más cargado, los datos que se envían y el costo de la barrera. En la figura, el proceso más lento fija la duración y los demás esperan. El diseño A paga dos barreras por año. El B paga una, pero calcula más filas.

**Detalle.**

- w es el máximo entre los procesos. En la microescala, el trabajo de cada uno es proporcional a sus celdas infestadas × 20 réplicas × 100 pasos.
- h es proporcional a *n*, las columnas del mapa, y no baja al agregar procesos. L tampoco. Por eso, con más procesos, comunicar pesa cada vez más.
- Usamos *n* para las columnas porque C ya es la capacidad de carga.

**Si preguntan.**

- *¿De dónde sale 4 + 2·inc?* En el diseño A, cada proceso envía a sus dos vecinos 1 + inc filas del mapa y 1 fila de lo emitido: 2·(1 + inc) + 2. En el B envía 2 + inc filas a cada uno: 2·(2 + inc). Es lo mismo.

## 17. Escalamiento fuerte: 7,4 veces más rápido con 8 núcleos

**Qué decir.** Escalamiento fuerte es resolver el mismo problema con más hebras. Con OpenMP y 8 hebras, el tiempo baja de 55 a 7,5 segundos: 7,4 veces más rápido, con una eficiencia de 0,93. Con 16 casi no mejora, porque los núcleos son 8. A la derecha están las combinaciones de procesos y hebras. Las que suman 16 rinden lo mismo, entre 7,6 y 7,8 veces: se comunica muy poco.

**Detalle.**

- Cada tabla usa el secuencial de su propio sistema: 55,4 s en Windows y 54,3 s en Ubuntu.
- En Windows, con hasta 8 hebras, cada una va fija en su núcleo. Con 16 hay dos por núcleo, y se gana sólo un 5 %.
- El guion en la tabla indica que no se midió, porque pasa de las 16 hebras del procesador.

**Si preguntan.**

- *¿Por qué 4 × 8 es tan lento?* Son 32 hebras en una máquina que ejecuta 16. Las que llegan a la barrera no sueltan el procesador (espera activa) y se lo quitan a las que calculan. Con `OMP_WAIT_POLICY=passive` se duermen: en 50 años, el tiempo baja de 6,04 a 1,95 s. La combinación 4 × 4 tarda 1,82 s.
- *¿Por qué con 8 en total Ubuntu da 4,5× y Windows 7,4×?* Ubuntu corre dentro de Windows (WSL2), y Windows decide en qué núcleo va cada procesador virtual. A veces pone dos en el mismo. No es un costo de BSP: con un solo proceso y 8 hebras, sin ningún mensaje, también da 4,5×.
- *¿Por qué no llega a 8×?* La causa más probable es la frecuencia del procesador, que baja cuando todos los núcleos trabajan.
- *¿Y con más años?* Es igual. Con 8 hebras da 7,30× con 10 años, 7,32× con 50 y 7,42× con 200.

## 18. G y L medidos, y diseño A contra diseño B

**Qué decir.** Medimos los parámetros de la máquina. Enviar un dato cuesta 4,4 nanosegundos y cada barrera, 7,5 microsegundos: comunicar toma menos del 0,1 % del tiempo. Por eso el diseño B no conviene aquí. Cada año ahorra una barrera, 0,07 milisegundos, y paga 13,6 milisegundos por recalcular seis filas. El modelo BSP predijo que B tardaría 0,68 segundos más, y medimos 0,63.

**Detalle.**

- G es la pendiente de la recta, y L, el punto de partida: lo que tarda un superpaso sin datos.
- Con 8 procesos, comunicar cuesta unos 22 µs por año. El año completo tarda unos 65 ms.
- Con mensajes de un solo número (`bsp_put`), cada uno cuesta 53,1 ns: es el costo fijo por mensaje. Con bloques grandes, como los halos, baja a 4,4 ns por dato.
- Recalcular una fila cuesta 2,27 ms con 16 procesos.

**Si preguntan.**

- *La barrera, ¿cuesta 7,5 µs o 0,07 ms?* Depende de los procesos: 7,5 µs con 8 y 69 µs (0,07 ms) con 16, porque ahí comparten núcleo de a dos. La comparación de A con B se hizo con 16.
- *¿Cuándo convendría el diseño B?* Cuando una barrera cueste tanto como recalcular el halo: por ejemplo, en un clúster con una red lenta y menos trabajo por celda.
- *¿Qué tan bien predice el modelo el tiempo total?* Con 2 y 16 procesos se equivoca en 0 y 4 %. Con 4 y 8 se queda corto en 9 y 17 %, porque falta sumar espera: el proceso más lento no siempre es el mismo.
- *¿Por qué los puntos no caen justo en la recta?* Son decenas de microsegundos, y cualquier interrupción del sistema se nota (R² = 0,86).

## 19. Desbalance: el superpaso dura lo que el más lento

**Qué decir.** Si la plaga está concentrada, el trabajo también. Con 16 procesos, sólo 6 franjas tienen plaga al empezar. El proceso más cargado calcula 68 veces lo que el menos cargado, que pasa casi todo el tiempo esperando. Entre hebras sí se puede repartir mejor: con reparto dinámico, cada hebra que termina toma otra fila, y el tiempo baja de 0,61 a 0,21 segundos.

**Detalle.**

- El mapa parte con un disco infestado al centro y el resto vacío. Las celdas vacías no pasan por la microescala, así que no dan trabajo.
- Con 16 procesos y 50 años, el menos cargado espera 0,52 de los 0,53 s.
- Las barras de abajo son OpenMP con 8 hebras sobre el mismo mapa.

**Si preguntan.**

- *¿Se puede corregir entre procesos?* Sí, pero habría que mover filas de un proceso a otro, o dar menos filas a quien tiene más plaga. Es trabajo futuro.
- *¿Cuánto cuesta el reparto dinámico?* Casi nada: asignar una fila es despreciable frente a los milisegundos que toma calcularla.
- *¿Y repartir las filas de forma alternada entre procesos?* Cada fila necesitaría como halo filas de otros dos procesos, así que cada proceso tendría que enviar todas las suyas, todos los años.

## 20. Calibración con datos reales: 50 000 simulaciones en paralelo

**Qué decir.** Calibrar es buscar los parámetros con que el modelo reproduce una plaga real. Usamos el mapa que publicaron los autores, con 260 celdas de pinos muertos. Corrimos 50 000 simulaciones independientes en 3 minutos y 37 segundos. Llegamos a lo mismo que ellos: φ, la supervivencia, queda acotada, entre 0,52 y 0,62. En cambio γ₁, cuánto emite una celda, puede ser casi cualquiera.

**Detalle.**

- Los datos son la grilla de 30 × 30 de la figura 26 del artículo, digitalizada, más el ruido que consideran los autores.
- El método es el del código de los autores (paquete BET). Parte de todos los valores posibles de los parámetros y da más peso a los que reproducen lo observado: posterior = prior · π_obs(Q) / π_pred(Q).
- Son 1000 pares (γ₁, φ) × 50 réplicas, desde un foco de 7 celdas y durante 70 años.
- φ depende de qué se compara: 0,57 con las celdas afectadas, 0,50 con la densidad media y 0,42 con la complejidad, que mide qué tan irregular es el borde de la mancha.
- El speedup es de 7,56× con 8 hebras y 8,16× con 16.

**Si preguntan.**

- *¿Por qué 70 años?* El artículo no dice desde qué estado parte ni cuántos años simula. Con 30, nuestro modelo no llegaba al tamaño observado. Con 70, las 260 celdas quedan cerca de la mediana.
- *¿Y si la plaga tuviera otra edad?* φ cambia: va de 0,82 con 50 años a 0,49 con 80. Con la complejidad varía menos, de 0,49 a 0,40. Por eso decimos que el resultado vale para 70 años.
- *¿Coincide con las cifras del artículo?* La comparación es cualitativa: los autores no dan valores numéricos para los datos reales.
- *¿Es reproducible?* Sí. Con otro número de hebras y en otro computador, el archivo de resultados es el mismo, byte a byte.

## 21. Conclusiones

**Qué decir.** El modelo se paraleliza bien porque cada celda depende sólo de vecinas cercanas. Todas las versiones dan el mismo resultado, bit a bit. Con 8 núcleos es 7,4 veces más rápido. El modelo BSP anticipó qué diseño convenía. Aprendimos que una base secuencial lenta infla el speedup, así que primero la mejoramos. Y la calibración llega a lo mismo que los autores.

**Detalle.**

- El sorteo de participación ensancha el halo en una fila.
- Antes de mejorar la versión secuencial, dos hebras en el mismo núcleo rendían el doble que una. Era señal de que la base era ineficiente. Al reescribir la microescala, el tiempo secuencial bajó a la mitad.
- Medir con cuidado también fue fijar las hebras a los núcleos, descartar una corrida de calentamiento, usar la mediana y comparar cada sistema con su propio secuencial.

**Si preguntan.**

- *¿Cuál es el aporte del equipo?* Reformular el modelo con vecindad local para que sea un stencil, implementarlo en C en tres versiones con el mismo resultado, y medir y explicar su rendimiento con el modelo BSP.

## 22. Trabajo futuro

**Qué decir.** Quedan seis pasos abiertos. Cuatro son del modelo: calibrar con la imagen original, estimar la edad de la plaga, comparar la velocidad de avance e incorporar el clima. Dos son de la paralelización: repartir las filas según la carga y medir en un clúster.

**Detalle.**

- **Imagen original.** Está en el repositorio ScienceBase, pero su servidor no respondió. Por eso usamos la figura del artículo.
- **Edad de la plaga.** φ cambia según los años que se supongan. Habría que estimar la edad junto con γ₁ y φ, en vez de fijarla en 70 años.
- **Velocidad de avance.** Compararla con la del modelo original mostraría cuánto cambia el resultado por usar la vecindad local.
- **Clima.** Hoy b y d son iguales todos los años. Los autores las cambian para imitar años fríos y cálidos; falta hacerlo con temperaturas reales de la zona.
- **Reparto por carga.** Hoy cada proceso recibe el mismo número de filas. Darle menos a quien tiene más plaga reduciría la espera en la barrera.
- **Clúster.** En una sola máquina, G y L son muy pequeños. En un clúster comunicar cuesta más, y el diseño B podría ganar.

**Si preguntan.**

- *¿Incorporar el clima obliga a cambiar la paralelización?* No. Cambian las tasas de la regla 1, que no mira a las vecinas.

## 23. Referencias

**Detalle.**

- El artículo cita el código de los autores como `Irene-liu-724/MPB-Infestation`. Hoy está en `liu-yanjun-dev/MPB-Infestation`.
- Las cifras de la epidemia son de Natural Resources Canada.
- Butler y otros (2018) y BET son el método de la calibración.
- Carroll y otros (2017) presentan MPBSpread, otro autómata celular del escarabajo, aplicado en Alberta.
