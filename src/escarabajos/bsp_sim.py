"""Versión distribuida con el modelo BSP (Bulk Synchronous Parallel).

Modelo (Valiant 1990; material del curso "Modelos BSP y Map-Reduce"):
    p procesadores con memoria local. El programa avanza en SUPERPASOS:
        1. cómputo sobre datos locales (aquí, con hebras OpenMP / Numba prange)
        2. envío de mensajes (bsp_send)
        3. barrera (bsp_sync): los mensajes quedan disponibles al empezar el
           superpaso siguiente (bsp_get_message)
    Costo de un superpaso: w + h*G + L

Diseño propuesto:
    - Franjas de filas: cada procesador (bsp_pid) tiene un bloque contiguo.
    - Una fila de halo arriba y otra abajo; en los extremos del mapa el halo
      queda en 0 (frontera absorbente).

Diseño A (halo de 1 fila): 2 superpasos por año
    superpaso 1: microescala -> bsp_send(filas borde de P) -> bsp_sync -> leer halos
    superpaso 2: emisión     -> bsp_send(filas borde de E) -> bsp_sync -> leer halos
                 actualización + doble buffer
    T_año = w_micro + w_disp + 2 * (2C*G + L)

Diseño B (halo de 2 filas): 1 superpaso por año, con 2 filas extra recalculadas
    T_año = w' + 4C*G + L

Las estadísticas del año (población, celdas infestadas) viajan junto con los
mensajes del superpaso siguiente, en vez de una reducción aparte.

Pendiente de confirmar con el profesor: OpenMP literal (C + BSPlib) o Python
(Numba prange + estas primitivas implementadas sobre mpi4py).
"""


# --- Primitivas BSP --------------------------------------------------------
# Si el proyecto queda en Python, se implementan sobre mpi4py; si queda en C,
# se usa una biblioteca BSPlib y este módulo sirve como referencia del diseño.

def bsp_pid():
    """Número de este procesador (0 ... p-1). TODO"""
    raise NotImplementedError


def bsp_nprocs():
    """Número de procesadores p. TODO"""
    raise NotImplementedError


def bsp_send(destino, mensaje):
    """Deposita un mensaje para `destino`; se entrega en el próximo bsp_sync(). TODO"""
    raise NotImplementedError


def bsp_sync():
    """Barrera: entrega todos los mensajes depositados en el superpaso. TODO"""
    raise NotImplementedError


def bsp_get_message():
    """Siguiente mensaje recibido en el superpaso anterior (o None). TODO"""
    raise NotImplementedError


# --- Simulación ----------------------------------------------------------------

def reparto_filas(rows, nprocs, pid):
    """Filas [inicio, fin) que le tocan al procesador `pid`, lo más parejo posible. TODO"""
    raise NotImplementedError


def enviar_halos(A, pid, nprocs, ancho=1):
    """bsp_send de las `ancho` primeras filas al vecino de arriba y de las
    `ancho` últimas al de abajo. TODO"""
    raise NotImplementedError


def leer_halos(A, ancho=1):
    """Después de bsp_sync(): copia los mensajes recibidos a las filas de halo. TODO"""
    raise NotImplementedError


def simular_bsp(params, P0_global, diseno="A"):
    """Simulación BSP + OpenMP. Devuelve el resultado completo en el procesador 0.

    Registrar por procesador y por superpaso: w (cómputo), h (celdas enviadas)
    y el tiempo de espera en bsp_sync(), para el análisis de costo y desbalance.

    TODO
    """
    raise NotImplementedError
