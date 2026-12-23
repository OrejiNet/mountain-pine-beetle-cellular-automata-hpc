import os, subprocess, json, csv, sys, statistics as st, time
os.chdir(os.path.expanduser("~/mpb")); O="resultados/benchmark_i9/"
E=dict(os.environ,OMP_NUM_THREADS="1")
def corre(p,dis,ini,inc,anios):
    op=f"--filas 256 --cols 256 --anios {anios} --inicial {ini} --salida /tmp/falta".split()+([] if inc else ["--sin-inclusion"])
    cmd=["./build/simular"]+op if p==0 else ["mpirun","--bind-to","none","--oversubscribe","--mca","osc","^ucx","-x","OMP_NUM_THREADS","-np",str(p),"./build/simular_bsp"]+op+["--diseno",dis]
    r=subprocess.run(cmd,env=E,capture_output=True,text=True,errors="replace")
    if r.returncode: sys.exit(f"fallo {cmd}: {r.stderr[-400:]}")
    d=json.load(open("/tmp/falta/resumen.json")); assert d["anios"]==anios and d["procesadores"]==max(p,1); return d
def tanda(conf,n,ruta,modo):
    for c in conf: corre(*c[:4],10)
    R={c:[] for c in conf}; t0=time.time()
    for k in range(n):
        for c in conf: R[c].append(corre(*c))
        print(f"{modo} vuelta {k+1}/{n} {time.time()-t0:.0f} s",flush=True)
    with open(O+ruta,"w",newline="") as f:
        w=csv.writer(f); w.writerow("modo,procesadores,hebras,diseno,inicial,schedule,inclusion,anios,tiempo_s,min_s,max_s,speedup,eficiencia,w_max,w_min,espera_max".split(","))
        for c in conf:
            p,dis,ini,inc,an=c; v=sorted(R[c],key=lambda d:d["t_total"]); m=v[len(v)//2]; t=m["t_total"]
            s=[x for x in conf if x[0]==0 and x[2:]==(ini,inc,an)][0]; b=st.median(d["t_total"] for d in R[s])
            me=m.get("metricas",[]) if p else []; W=[x["w"] for x in me]; es=[x["espera"] for x in me]
            fila=[modo,max(p,1),1,dis,ini,"static",inc,an,f"{t:.6f}",f"{v[0]['t_total']:.6f}",f"{v[-1]['t_total']:.6f}",f"{b/t:.4f}",f"{b/t/max(p,1):.4f}"]+([f"{max(W):.6f}",f"{min(W):.6f}",f"{max(es):.6f}"] if W else ["","",""])
            w.writerow(fila); print("  ",*fila[1:],flush=True)
r=subprocess.run("mpirun --bind-to none --oversubscribe --mca osc ^ucx -np 16 ./build/medir_gl resultados/benchmark_i9 2>/dev/null | tr -d '\\0' | tail -3",shell=True,capture_output=True,text=True,errors="replace"); print(r.stdout)
tanda([(p,d,i,1,a) for a in (10,50) for i in ("uniforme","mancha") for p,d in ((0,"S"),(8,"A"),(16,"A"))],5,"desbalance_bsp.csv","desbalance")
tanda([(p,d,"uniforme",inc,50) for inc in (1,0) for p,d in ((0,"S"),(2,"A"),(2,"B"),(4,"A"),(4,"B"),(8,"A"),(8,"B"),(16,"A"),(16,"B"))],5,"ab_50_anios.csv","ab")
