# todas las combinaciones p x h en WSL con 50 y 200 anios; 3 corridas intercaladas, tras una de calentamiento de 10 anios
import os, subprocess, re, csv, sys, statistics as st, time, json
os.chdir(os.path.expanduser("~/mpb"))
CONF=[(0,1)]+[(1,1),(1,2),(2,1),(1,4),(2,2),(4,1),(1,8),(2,4),(4,2),(8,1),(1,16),(2,8),(4,4),(8,2),(16,1),(4,8)]
def corre(p,h,anios):
    op=f"--filas 256 --cols 256 --anios {anios} --inicial uniforme --salida /tmp/larga".split()
    env=dict(os.environ,OMP_NUM_THREADS=str(h))
    if p==0: cmd=["./build/simular"]+op
    else: cmd=["mpirun","--bind-to","none","--oversubscribe","--mca","osc","^ucx","-x","OMP_NUM_THREADS","-np",str(p),"./build/simular_bsp"]+op+["--diseno","A"]
    r=subprocess.run(cmd,env=env,capture_output=True,text=True,errors="replace")
    if r.returncode: sys.exit(f"fallo {p}x{h}: {r.stderr[-500:]}")
    d=json.load(open("/tmp/larga/resumen.json")); assert d["anios"]==anios and d["hebras"]==h and d["procesadores"]==max(p,1)
    return d["t_total"]
for c in CONF: corre(*c,10)
os.makedirs("resultados/benchmark_i9",exist_ok=True)
for anios in (50,200):
    t={c:[] for c in CONF}; ini=time.time()
    for rep in range(3):
        for c in CONF: t[c].append(corre(*c,anios))
        print(f"{anios} anios, vuelta {rep+1}/3, {time.time()-ini:.0f} s",flush=True)
    base=st.median(t[0,1])
    with open(f"resultados/benchmark_i9/wsl_{anios}_anios.csv","w",newline="") as f:
        w=csv.writer(f); w.writerow("version,procesadores,hebras,anios,tiempo_s,min_s,max_s,speedup,eficiencia".split(","))
        for (p,h),v in t.items():
            m=st.median(v); s=base/m; w.writerow(["secuencial" if p==0 else "bsp_A",max(p,1),h,anios,f"{m:.6f}",f"{min(v):.6f}",f"{max(v):.6f}",f"{s:.4f}",f"{s/(max(p,1)*h):.4f}"])
            print(f"  {'sec' if p==0 else f'{p}x{h}':6s} {m:8.3f} ({min(v):.3f}-{max(v):.3f}) {s:.2f}x",flush=True)
