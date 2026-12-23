#!/usr/bin/env python3
"""Genera informe/resultados.tex (macros y tablas) desde resultados/benchmark_i9/informe
(ver scripts/consolidar_i9.py).

Así cada número del informe sale de las mediciones y no se copia a mano.
    .venv/bin/python scripts/tablas_informe.py [--bench resultados/benchmark_i9/informe] [--salida informe/resultados.tex]
"""

import argparse
import csv
import json
import os
import re

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def leer(ruta):
    with open(ruta) as f:
        return list(csv.DictReader(f))


def num(x, dec=2):
    """Número con coma decimal (estilo del informe)."""
    return f"{x:.{dec}f}".replace(".", "{,}")


def buscar(filas, **cond):
    for f in filas:
        if all(str(f[k]) == str(v) for k, v in cond.items()):
            return f
    raise KeyError(cond)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bench", default=os.path.join(RAIZ, "resultados", "benchmark_i9", "informe"))
    ap.add_argument("--salida", default=os.path.join(RAIZ, "informe", "resultados.tex"))
    ap.add_argument("--mapa-filas", default="60")
    ap.add_argument("--mapa-anios", default="60")
    ap.add_argument("--calibracion", default=os.path.join(RAIZ, "resultados", "calibracion"))
    a = ap.parse_args()
    B = a.bench
    out = []          # tablas
    macros = []       # macros sueltas (se escriben antes que las tablas)

    def macro(nombre, valor):
        macros.append(f"\\newcommand{{\\{nombre}}}{{{valor}}}")

    # ---------------------------------------------------------------- máquina
    maquina, nucleos = "procesador de 4 núcleos físicos", 4
    ruta = os.path.join(B, "maquina.txt")
    if os.path.exists(ruta):
        texto = open(ruta, encoding="utf-8").read()
        n = re.search(r"Core\(s\) per socket:\s*(\d+)", texto)
        h = re.search(r"Thread\(s\) per core:\s*(\d+)", texto)
        nucleos = int(n.group(1)) if n else nucleos
        m = re.search(r"Model name:\s*(.+)", texto)
        if m:
            maquina = (m.group(1).strip().replace("(R)", "").replace("(TM)", "")
                       + f" ({nucleos} núcleos físicos, {nucleos * int(h.group(1) if h else 2)} hebras)")
    macro("Maquina", maquina)
    macro("MapaFilas", a.mapa_filas)
    macro("MapaAnios", a.mapa_anios)

    # ---------------------------------------------------------------- escala
    heb = leer(os.path.join(B, "hebras.csv"))
    bsp = leer(os.path.join(B, "bsp.csv"))
    hib = leer(os.path.join(B, "hibrido.csv"))
    T1 = float(buscar(heb, hebras=1)["tiempo_s"])
    macro("TSecuencial", num(T1))
    for nombre, filas, campo in (("OMP", heb, "hebras"), ("BSP", bsp, "procesadores")):
        for k, palabra in ((2, "dos"), (4, "cuatro"), (8, "ocho"), (16, "dieciseis")):
            try:
                f = buscar(filas, **{campo: k})
            except KeyError:
                continue
            macro(f"Sp{nombre}{palabra}", num(float(f["speedup"])))
            macro(f"Ef{nombre}{palabra}", num(float(f["eficiencia"])))
            macro(f"T{nombre}{palabra}", num(float(f["tiempo_s"])))
    tb1 = float(buscar(bsp, procesadores=1)["tiempo_s"])
    macro("TBSPuno", num(tb1))
    ruta_bc = os.path.join(B, "base_comun.csv")
    if os.path.exists(ruta_bc):
        bc = [f for f in leer(ruta_bc) if f["inicial"] == "uniforme" and f["inclusion"] == "1"][0]
        macro("TSecuencialBSP", num(float(bc["mediana_s"])))
        macro("BaseMin", num(float(bc["min_s"])))
        macro("BaseMax", num(float(bc["max_s"])))
        macro("BaseN", bc["n"])
    for f in hib:
        en_letras = {"1": "uno", "2": "dos", "4": "cuatro", "8": "ocho", "16": "dieciseis"}
        nombre = en_letras[f["procesadores"]].capitalize() + "x" + en_letras[f["hebras"]]
        macro(f"SpHib{nombre}", num(float(f["speedup"])))
        macro(f"THib{nombre}", num(float(f["tiempo_s"])))

    out += ["", r"\newcommand{\TablaEscala}{%", r"\begin{tabular}{rrcrr}", r"\toprule",
            r"Hebras & Tiempo (s) & mín.--máx. & Speedup & Eficiencia \\", r"\midrule"]
    for f in heb:
        h = int(f["hebras"])
        rango = f"{num(float(f['min_s']))}--{num(float(f['max_s']))}" if f.get("min_s") else "--"
        out.append(f"{h}{' (HT)' if h > nucleos else ''} & {num(float(f['tiempo_s']))} & "
                   f"{rango} & {num(float(f['speedup']))} & "
                   f"{num(float(f['eficiencia']))} \\\\")
    out += [r"\bottomrule", r"\end{tabular}}"]

    # matriz p x h: speedup y, debajo, el tiempo
    celdas = {(int(f["procesadores"]), int(f["hebras"])): f for f in bsp + hib}
    hs = sorted({h for _, h in celdas})
    out += ["", r"\newcommand{\TablaMatriz}{%", r"\begin{tabular}{l" + "r" * len(hs) + "}", r"\toprule",
            " & " + " & ".join(f"{h} hebra{'s' if h > 1 else ''}" for h in hs) + r" \\", r"\midrule"]
    for p in sorted({p for p, _ in celdas}):
        fila = [celdas.get((p, h)) for h in hs]
        out.append(f"$p = {p}$ & " + " & ".join(num(float(f["speedup"])) if f else "--" for f in fila) + r" \\")
        out.append(" & " + " & ".join(r"{\footnotesize\color{gris} " + num(float(f["tiempo_s"]), 1) + " s}" if f else ""
                                      for f in fila) + r" \\[2pt]")
    out += [r"\bottomrule", r"\end{tabular}}"]

    # ---------------------------------------------------------------- G y L
    gl = {}
    for p in (2, 4, 8, 16):
        ruta = os.path.join(B, f"gl_p{p}.json")
        if os.path.exists(ruta):
            gl[p] = json.load(open(ruta))
    palabra = {2: "Dos", 4: "Cuatro", 8: "Ocho", 16: "Dieciseis"}
    for p, d in gl.items():
        for modo in ("put", "send"):
            macro(f"G{modo}{palabra[p]}Ns", num(d[modo]["G_s"] * 1e9, 1))
            macro(f"L{modo}{palabra[p]}Us", num(d[modo]["L_s"] * 1e6, 1))
            macro(f"G{modo}{palabra[p]}Flops", num(d[modo]["G_flops"], 0))
            macro(f"L{modo}{palabra[p]}Flops", num(d[modo]["L_flops"], 0))
        macro(f"R{palabra[p]}Gflops", num(d["r_flops"] / 1e9, 2))
    out += ["", r"\newcommand{\TablaGL}{%", r"\begin{tabular}{lrrrrr}", r"\toprule",
            r"Forma & $p$ & $G$ (ns/\emph{double}) & $L$ (\textmu s) & $G$ (flops) & $R^2$ \\", r"\midrule"]
    for modo, nombre in (("put", r"\texttt{bsp\_put} de 1 palabra"), ("send", r"\texttt{bsp\_send} en bloques")):
        for p, d in gl.items():
            out.append(f"{nombre} & {p} & {num(d[modo]['G_s'] * 1e9, 1)} & {num(d[modo]['L_s'] * 1e6, 1)} & "
                       f"{num(d[modo]['G_flops'], 0)} & {num(d[modo]['R2'], 2)} \\\\")
    out += [r"\bottomrule", r"\end{tabular}}"]

    # ---------------------------------------------------------------- A vs B
    ab = leer(os.path.join(B, "ab.csv"))
    R = 256
    pmax = max(int(f["procesadores"]) for f in ab)
    out += ["", r"\newcommand{\TablaAB}{%", r"\begin{tabular}{llrrrrr}", r"\toprule",
            r"Inclusión & $p$ & $T_A$ (s) & $T_B$ (s) & $w_{\text{fila}}$ (ms) & $T_B - T_A$ medido (s) & predicho (s) \\",
            r"\midrule"]
    for inc in ("1", "0"):
        for p in sorted({int(f["procesadores"]) for f in ab}):
            fa = buscar(ab, inclusion=inc, procesadores=p, diseno="A")
            ta, anios = float(fa["tiempo_s"]), int(fa.get("anios") or 10)
            tb = float(buscar(ab, inclusion=inc, procesadores=p, diseno="B")["tiempo_s"])
            w_fila = ta * p / (anios * R)      # segundos por fila y año en esa misma configuración
            halo_b = 2 + int(inc)
            lados = 2 if p > 2 else 1          # procesos interiores recalculan halo arriba y abajo
            L = gl.get(p, gl.get(4, {"send": {"L_s": 0}}))["send"]["L_s"]
            pred = anios * (lados * halo_b * w_fila - L)
            out.append(f"{'sí' if inc == '1' else 'no'} & {p} & {num(ta)} & {num(tb)} & "
                       f"{num(w_fila * 1e3)} & {num(tb - ta, 3)} & {num(pred, 3)} \\\\")
            if inc == "1" and p == pmax:
                macro("WFilaMs", num(w_fila * 1e3, 2))
                macro("ABta", num(ta))
                macro("ABtb", num(tb))
                macro("ABdifMedida", num(tb - ta, 3))
                macro("ABdifPredicha", num(pred, 3))
                macro("ABporcentaje", num(100 * (tb - ta) / ta, 1))
    out += [r"\bottomrule", r"\end{tabular}}"]
    macro("WFilaSecMs", num(T1 / (int(heb[0].get("anios") or 10) * R) * 1e3, 2))

    # modelo completo w + hG + L del diseño A contra lo medido
    out += ["", r"\newcommand{\TablaModelo}{%", r"\begin{tabular}{rrrrrr}", r"\toprule",
            r"$p$ & $w$ (s) & $hG + L$ (s) & predicho (s) & medido (s) & diferencia \\", r"\midrule"]
    for f in ab:
        p = int(f["procesadores"])
        if f["diseno"] != "A" or f["inclusion"] != "1" or p not in gl:
            continue
        an, w, med = int(f.get("anios") or 10), float(f["w_max"]), float(f["tiempo_s"])
        vecinos = 2 if p > 2 else 1
        # por año: 2 filas de P y 1 de S (con inclusión) a cada vecino, y dos barreras
        com = an * (vecinos * 3 * 256 * gl[p]["send"]["G_s"] + 2 * gl[p]["send"]["L_s"])
        out.append(f"{p} & {num(w)} & {num(com, 4)} & {num(w + com)} & {num(med)} & "
                   f"{num(100 * (w + com - med) / med, 1)}\\,\\% \\\\")
        macro(f"ModeloDif{palabra[p]}", num(100 * abs(w + com - med) / med, 0))
    out += [r"\bottomrule", r"\end{tabular}}"]

    # ------------------------------------------------------------ desbalance
    de = leer(os.path.join(B, "desbalance.csv"))
    out += ["", r"\newcommand{\TablaDesbalance}{%", r"\begin{tabular}{llrrrrr}", r"\toprule",
            r"Versión & Inicial & Tiempo (s) & $w_{\max}$ (s) & $w_{\min}$ (s) & Espera (s) & $w_{\max}/w_{\min}$ \\",
            r"\midrule"]
    for f in de:
        if f["diseno"] == "S":
            ver = f"OpenMP, {f['hebras']} hebras, \\texttt{{{f['schedule']}}}"
            out.append(f"{ver} & {f['inicial']} & {num(float(f['tiempo_s']))} & -- & -- & -- & -- \\\\")
        else:
            wmax, wmin = float(f["w_max"]), float(f["w_min"])
            out.append(f"BSP A, $p={f['procesadores']}$ & {f['inicial']} & {num(float(f['tiempo_s']))} & "
                       f"{num(wmax)} & {num(wmin)} & {num(float(f['espera_max']))} & "
                       f"{num(wmax / wmin if wmin > 0 else float('inf'), 1)} \\\\")
    out += [r"\bottomrule", r"\end{tabular}}"]
    try:
        st = float(buscar(de, diseno="S", schedule="static")["tiempo_s"])
        dy = float(buscar(de, diseno="S", schedule="dynamic")["tiempo_s"])
        macro("DesStatic", num(st))
        macro("DesDynamic", num(dy))
        macro("DesMejora", num(100 * (st - dy) / st, 0))
        macro("DesVeces", num(st / dy, 1))
        m = buscar(de, diseno="A", inicial="mancha")
        u = buscar(de, diseno="A", inicial="uniforme")
        macro("DesManchaRazon", num(float(m["w_max"]) / max(float(m["w_min"]), 1e-9), 0))
        macro("DesManchaT", num(float(m["tiempo_s"])))
        macro("DesManchaEspera", num(float(m["espera_max"])))
        macro("DesUnifEspera", num(float(u["espera_max"]), 3))
    except KeyError:
        pass


    # ---------------------------------------------------------------- calibración
    Cdir = a.calibracion
    ruta = os.path.join(Cdir, "posterior.json")
    if os.path.exists(ruta):

        po = json.load(open(ruta))
        nombres = {"afectadas": "Afectadas", "densidad": "Densidad", "complejidad": "Complejidad"}
        macro("CalMuestras", str(po["muestras"]))
        ob = po["observado_sin_ruido"]
        macro("CalObsAfectadas", str(int(ob["afectadas"])))
        om = po["observado_media"]
        macro("CalObsRuidoAfectadas", num(om["afectadas"], 0))
        out += ["", r"\newcommand{\TablaCalibracion}{%", r"\begin{tabular}{lrrrcc}", r"\toprule",
                r"Estadística & $E[r]$ & $n_{\text{ef}}$ & Observado & $\gamma_1$ (mediana, 90\,\%) & $\varphi$ (mediana, 90\,\%) \\",
                r"\midrule"]
        etiqueta = {"afectadas": "celdas afectadas", "densidad": "densidad media", "complejidad": "complejidad"}
        for est, e in po["por_estadistica"].items():
            g, ph = e["gamma1"], e["phi"]
            dec = 0 if est == "afectadas" else 3
            out.append(f"{etiqueta[est]} & {num(e['E_r'])} $\\pm$ {num(e.get('E_r_se', 0))} & "
                       f"{num(e['muestras_efectivas'], 0)} & {num(om[est], dec)} & "
                       f"{num(g['q50'])} [{num(g['q05'])}; {num(g['q95'])}] & "
                       f"{num(ph['q50'])} [{num(ph['q05'])}; {num(ph['q95'])}] \\\\")
            n = nombres[est]
            macro(f"CalPhi{n}", num(ph["q50"]))
            macro(f"CalPhiBajo{n}", num(ph["q05"]))
            macro(f"CalPhiAlto{n}", num(ph["q95"]))
            macro(f"CalEr{n}", num(e["E_r"]))
        nef = [e["muestras_efectivas"] for e in po["por_estadistica"].values()]
        macro("CalNefMin", num(min(nef), 0))
        macro("CalNefMax", num(max(nef), 0))
        out += [r"\bottomrule", r"\end{tabular}}"]
    # Los tiempos salen de la carpeta de mediciones si están ahí; el posterior es el mismo en
    # cualquier máquina (la corrida principal da el mismo archivo, byte a byte).
    Tdir = B if os.path.exists(os.path.join(B, "simulaciones.log")) else Cdir
    ruta = os.path.join(Tdir, "simulaciones.log")
    if os.path.exists(ruta):
        m = re.search(r"t_total=([\d.]+) hebras=(\d+) muestras=(\d+) replicas=(\d+)", open(ruta).read())
        macro("CalTiempoMin", num(float(m.group(1)) / 60, 1))
        macro("CalHebras", m.group(2))
        macro("CalReplicas", m.group(4))
        macro("CalSimulaciones", f"{int(m.group(3)) * int(m.group(4)):,}".replace(",", "\\,"))
    ruta = os.path.join(Tdir, "escalamiento.csv")
    if os.path.exists(ruta):
        esc = {int(f["hebras"]): float(f["tiempo_s"]) for f in leer(ruta)}
        for h, n in ((2, "dos"), (4, "cuatro"), (8, "ocho"), (16, "dieciseis")):
            if h in esc:
                macro(f"CalSp{n}", num(esc[1] / esc[h]))
    ruta = os.path.join(Cdir, "sensibilidad_T.csv")
    if os.path.exists(ruta):
        se = leer(ruta)
        out += ["", r"\newcommand{\TablaSensibilidad}{%", r"\begin{tabular}{rccc}", r"\toprule",
                r"Años $T$ & \multicolumn{3}{c}{mediana de $\varphi$ según la estadística} \\",
                r" & celdas afectadas & densidad media & complejidad \\",
                r" & \multicolumn{3}{c}{\footnotesize (entre paréntesis, $n_{\text{ef}}$)} \\", r"\midrule"]
        for T in sorted({f["anios"] for f in se}, key=int):
            v = {f["estadistica"]: f"{num(float(f['phi_q50']))} ({num(float(f['n_ef']), 0)})"
                 for f in se if f["anios"] == T}
            out.append(f"{T} & {v['afectadas']} & {v['densidad']} & {v['complejidad']} \\\\")
        for est, n in (("afectadas", "Afectadas"), ("complejidad", "Complejidad")):
            v = [float(f["phi_q50"]) for f in se if f["estadistica"] == est]
            macro(f"Sens{n}Max", num(max(v)))
            macro(f"Sens{n}Min", num(min(v)))
        out += [r"\bottomrule", r"\end{tabular}}"]

    with open(a.salida, "w", encoding="utf-8", newline="\n") as f:
        cabecera = ["% Generado por scripts/tablas_informe.py — no editar a mano.", ""]
        f.write("\n".join(cabecera + macros + out) + "\n")
    print(f"escrito {a.salida}")


if __name__ == "__main__":
    main()
