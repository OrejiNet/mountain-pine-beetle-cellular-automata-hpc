# Uso: bash wsl_espera_activa.sh <carpeta de este script>. Costo de una región paralela vacía y 4x8 con espera activa o pasiva.
cd ~/mpb; gcc -O2 -fopenmp "$1/region_paralela.c" -o /tmp/region
for h in 2 4 8 16; do OMP_NUM_THREADS=$h /tmp/region; done
op="--filas 256 --cols 256 --anios 50 --inicial uniforme --salida /tmp/c8 --diseno A"
una(){ p=$1; h=$2; shift 2; env OMP_NUM_THREADS=$h "$@" mpirun --bind-to none --oversubscribe --mca osc ^ucx -x OMP_NUM_THREADS -x OMP_WAIT_POLICY -x GOMP_SPINCOUNT -np $p ./build/simular_bsp $op >/dev/null 2>&1; python3 -c "import json;print(round(json.load(open('/tmp/c8/resumen.json'))['t_total'],3),end=' ')"; }
unset OMP_WAIT_POLICY
for r in 1 2 3; do
 echo; echo -n "4x4 normal: "; una 4 4 A=1
 echo -n " 4x4 pasiva: "; una 4 4 OMP_WAIT_POLICY=passive
 echo -n " 4x8 normal: "; una 4 8 A=1
 echo -n " 4x8 pasiva: "; una 4 8 OMP_WAIT_POLICY=passive
 echo -n " 1x32 pasiva: "; una 1 32 OMP_WAIT_POLICY=passive
 echo -n " 1x32 normal: "; una 1 32 A=1
done; echo
