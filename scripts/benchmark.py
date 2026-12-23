#!/usr/bin/env python3
"""Mediciones de rendimiento: lanza los binarios de C y junta los tiempos.

El modelo está en C; este script sólo arma las corridas, repite cada una y se
queda con la mediana. Todo corre en la misma máquina: con p * hebras hasta los
núcleos físicos cada hebra tiene su núcleo; hasta el doble, comparten núcleo de a
dos (hyperthreading); más allá, se turnan. Los núcleos se leen del sistema.

Modos:
    hebras      OpenMP con 1, 2, 4, ... hasta --max hebras (núcleos fijos con el 0 al final, OMP_PROC_BIND=close)
    bsp         BSP con 1, 2, 4, ... hasta --max procesadores, 1 hebra cada uno
    hibrido     configuraciones p x h de --configs (por defecto 4x1,2x2,1x4)
    ab          diseños A y B, con y sin inclusión, para p en --procs
    desbalance  BSP con p = --procs (uniforme vs mancha) y OpenMP --max hebras
                (mancha con schedule static vs dynamic)

Uso:
    python scripts/benchmark.py --modo hebras --max 8
    python scripts/benchmark.py --modo bsp --max 4 --diseno A
    python scripts/benchmark.py --modo hibrido --configs 4x1,2x2,1x4

Salida: resultados/benchmark/<modo>.csv con columnas
    modo,procesadores,hebras,diseno,inicial,schedule,inclusion,tiempo_s,
    speedup,eficiencia,w_max,w_min,espera_max
speedup = T_secuencial(1 hebra, misma configuración del modelo) / T.
"""

import argparse
import csv
import glob
import json
import os
import shutil
import statistics
import subprocess
import sys
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIMULAR = os.path.join(RAIZ, "build", "simular")
SIMULAR_BSP = os.path.join(RAIZ, "build", "simular_bsp")
# --oversubscribe: sin él, OpenMPI no lanza más procesos que núcleos físicos.
MPIRUN = ["mpirun", "--bind-to", "none", "--oversubscribe", "--mca", "osc", "^ucx",
          "-x", "OMP_NUM_THREADS"]


def nucleos_fisicos():
    """Hebras de hardware de cada núcleo, p. ej. [(2, 3), (4, 5), (6, 7), (0, 1)], con el
    núcleo de la CPU 0 al final."""
    grupos = set()
    for ruta in glob.glob("/sys/devices/system/cpu/cpu[0-9]*/topology/thread_siblings_list"):
        with open(ruta) as f:
            cpus = []
            for tramo in f.read().strip().split(","):
                a, _, b = tramo.partition("-")
                cpus.extend(range(int(a), int(b or a) + 1))
        grupos.add(tuple(sorted(cpus)))
    grupos = sorted(grupos)
    if not grupos:
        sys.exit("no se pudo leer la topología de la CPU en /sys/devices/system/cpu")
    return grupos[1:] + grupos[:1]


NUCLEOS = nucleos_fisicos()
OMP_PLACES = ",".join("{" + ",".join(map(str, g)) + "}" for g in NUCLEOS)

COLUMNAS = ["modo", "procesadores", "hebras", "diseno", "inicial", "schedule", "inclusion",
            "tiempo_s", "speedup", "eficiencia", "w_max", "w_min", "espera_max"]


def potencias(maximo):
    n, salida = 1, []
    while n <= maximo:
        salida.append(n)
        n *= 2
    if salida[-1] != maximo:
        salida.append(maximo)
    return salida


class Banco:
    def __init__(self, args):
        self.args = args
        self.base_cache = {}

    def opciones_modelo(self, inicial, schedule, inclusion):
        a = self.args
        op = ["--filas", str(a.filas), "--cols", str(a.cols), "--anios", str(a.anios),
              "--inicial", inicial, "--schedule", schedule]
        if not inclusion:
            op.append("--sin-inclusion")
        return op

    def una_corrida(self, procesadores, hebras, diseno, inicial, schedule, inclusion):
        """Corre una vez y devuelve el resumen.json."""
        salida = tempfile.mkdtemp(prefix="mpb_bench_")
        try:
            env = dict(os.environ, OMP_NUM_THREADS=str(hebras))
            op = self.opciones_modelo(inicial, schedule, inclusion) + ["--salida", salida]
            if diseno == "S":
                # Núcleo 0 al final: en WSL atiende al sistema y es ~10 % más lento;
                # con "cores" la corrida de 1 hebra (la base del speedup) caería ahí.
                env.update(OMP_PLACES=OMP_PLACES, OMP_PROC_BIND="close")
                cmd = [SIMULAR] + op
            else:
                # Sin OMP_PROC_BIND: con --bind-to none, cada proceso ataría sus
                # hebras a los mismos primeros núcleos.
                env.pop("OMP_PROC_BIND", None)
                env.pop("OMP_PLACES", None)
                cmd = MPIRUN + ["-np", str(procesadores), SIMULAR_BSP] + op + ["--diseno", diseno]
            r = subprocess.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               text=True, errors="replace")
            if r.returncode != 0:
                sys.exit(f"falló: {' '.join(cmd)}\n{r.stderr}")
            with open(os.path.join(salida, "resumen.json")) as f:
                return json.load(f)
        finally:
            shutil.rmtree(salida, ignore_errors=True)

    def medir(self, procesadores, hebras, diseno, inicial, schedule, inclusion):
        """Mediana de --repeticiones corridas (tras una de calentamiento que se descarta);
        devuelve (tiempo, resumen de la corrida mediana)."""
        self.una_corrida(procesadores, hebras, diseno, inicial, schedule, inclusion)
        corridas = [self.una_corrida(procesadores, hebras, diseno, inicial, schedule, inclusion)
                    for _ in range(self.args.repeticiones)]
        corridas.sort(key=lambda d: d["t_total"])
        mediana = corridas[len(corridas) // 2]
        t = statistics.median(d["t_total"] for d in corridas)
        etiqueta = f"p={procesadores} h={hebras} {diseno} {inicial} {schedule} inc={int(inclusion)}"
        print(f"  {etiqueta:45s} t={t:8.3f} s", flush=True)
        return t, mediana

    def base(self, inicial, schedule, inclusion):
        clave = (inicial, schedule, inclusion)
        if clave not in self.base_cache:
            self.base_cache[clave], _ = self.medir(1, 1, "S", inicial, schedule, inclusion)
            # Cada base queda registrada: scripts/base_comun.py usa la mediana de todas.
            ruta = os.path.join(self.args.salida, "bases.csv")
            nuevo = not os.path.exists(ruta)
            os.makedirs(self.args.salida, exist_ok=True)
            with open(ruta, "a", newline="") as f:
                w = csv.writer(f)
                if nuevo:
                    w.writerow(["modo", "inicial", "schedule", "inclusion", "tiempo_s"])
                w.writerow([self.args.modo, inicial, schedule, int(inclusion), f"{self.base_cache[clave]:.6f}"])
        return self.base_cache[clave]

    def fila(self, modo, procesadores, hebras, diseno, inicial="uniforme", schedule="static",
             inclusion=True):
        t1 = self.base(inicial, schedule, inclusion)
        if diseno == "S" and procesadores == 1 and hebras == 1:
            t, res = t1, {}
        else:
            t, res = self.medir(procesadores, hebras, diseno, inicial, schedule, inclusion)
        met = res.get("metricas", [])
        w = [m["w"] for m in met]
        esp = [m["espera"] for m in met]
        nucleos = procesadores * hebras
        return {"modo": modo, "procesadores": procesadores, "hebras": hebras, "diseno": diseno,
                "inicial": inicial, "schedule": schedule, "inclusion": int(inclusion),
                "tiempo_s": f"{t:.6f}", "speedup": f"{t1 / t:.4f}",
                "eficiencia": f"{t1 / t / nucleos:.4f}",
                "w_max": f"{max(w):.6f}" if w else "", "w_min": f"{min(w):.6f}" if w else "",
                "espera_max": f"{max(esp):.6f}" if esp else ""}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--modo", choices=["hebras", "bsp", "hibrido", "ab", "desbalance"], default="hebras")
    ap.add_argument("--max", type=int, default=4, help="máximo de hebras o procesadores")
    ap.add_argument("--procs", default="2,4", help="procesadores para ab y desbalance (lista)")
    ap.add_argument("--configs", default="4x1,2x2,1x4", help="modo híbrido: lista p x hebras")
    ap.add_argument("--filas", type=int, default=256)
    ap.add_argument("--cols", type=int, default=256)
    ap.add_argument("--anios", type=int, default=10)
    ap.add_argument("--diseno", choices=["A", "B"], default="A")
    ap.add_argument("--repeticiones", type=int, default=5, help="se reporta la mediana")
    ap.add_argument("--salida", default=os.path.join(RAIZ, "resultados", "benchmark"))
    args = ap.parse_args()

    banco = Banco(args)
    filas = []
    print(f"modo {args.modo}: grilla {args.filas}x{args.cols}, {args.anios} años, "
          f"{args.repeticiones} repeticiones; {len(NUCLEOS)} núcleos físicos", flush=True)
    if args.modo == "hebras":
        for n in potencias(args.max):
            filas.append(banco.fila("hebras", 1, n, "S"))
    elif args.modo == "bsp":
        for p in potencias(args.max):
            filas.append(banco.fila("bsp", p, 1, args.diseno))
    elif args.modo == "hibrido":
        for conf in args.configs.split(","):
            p, h = (int(x) for x in conf.lower().split("x"))
            filas.append(banco.fila("hibrido", p, h, args.diseno))
    elif args.modo == "ab":
        for inclusion in (True, False):
            for p in (int(x) for x in args.procs.split(",")):
                for d in ("A", "B"):
                    filas.append(banco.fila("ab", p, 1, d, inclusion=inclusion))
    elif args.modo == "desbalance":
        for p in (int(x) for x in args.procs.split(",")):
            for inicial in ("uniforme", "mancha"):
                filas.append(banco.fila("desbalance", p, 1, args.diseno, inicial=inicial))
        for schedule in ("static", "dynamic"):
            filas.append(banco.fila("desbalance", 1, args.max, "S", inicial="mancha", schedule=schedule))

    os.makedirs(args.salida, exist_ok=True)
    ruta = os.path.join(args.salida, f"{args.modo}.csv")
    with open(ruta, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=COLUMNAS)
        w.writeheader()
        w.writerows(filas)
    print(f"escrito {ruta}")


if __name__ == "__main__":
    main()
