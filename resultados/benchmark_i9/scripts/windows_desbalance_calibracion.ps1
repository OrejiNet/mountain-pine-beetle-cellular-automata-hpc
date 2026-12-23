$env:PATH='C:\msys64\ucrt64\bin;'+$env:PATH
$dir=$PSScriptRoot; $ic=[Globalization.CultureInfo]::InvariantCulture; $masc=@{1=0x4;2=0x14;4=0x154;8=0x5555;16=0xFFFF}
$yo=[Diagnostics.Process]::GetCurrentProcess(); $orig=$yo.ProcessorAffinity
function Get-Tiempo($o){ [double]::Parse(($o|Select-String 't_total=([\d.]+)').Matches[0].Groups[1].Value,$ic) }
function Get-Mediana($v){ ($v|Sort-Object)[[int][math]::Floor($v.Count/2)] }
$cal='--anios','70','--foco','15,7'
"hebras_mancha,schedule,anios,tiempo_s,min_s,max_s"
foreach($a in 10,50){ $r=@{static=@();dynamic=@()}; $env:OMP_NUM_THREADS='8'; $yo.ProcessorAffinity=[IntPtr]0x5555
  for($i=0;$i -lt 6;$i++){ foreach($sch in 'static','dynamic'){ $t=Get-Tiempo (& "$dir\simular.exe" --filas 256 --cols 256 --anios $a --inicial mancha --schedule $sch --salida "$dir\t"); if($i){$r[$sch]+=$t} } }
  foreach($sch in 'static','dynamic'){ $m=$r[$sch]|Measure-Object -Min -Max; [string]::Format($ic,'8,{0},{1},{2:f6},{3:f6},{4:f6}',$sch,$a,(Get-Mediana $r[$sch]),$m.Minimum,$m.Maximum) } }
"hebras,tiempo_s,min_s,max_s"
$r=@{}; foreach($h in 1,2,4,8,16){$r[$h]=@()}
for($i=0;$i -lt 3;$i++){ foreach($h in 1,2,4,8,16){ $env:OMP_NUM_THREADS="$h"; $yo.ProcessorAffinity=[IntPtr]$masc[$h]
  $r[$h]+=Get-Tiempo (& "$dir\calibrar.exe" --muestras 100 --replicas 10 @cal --semilla 1 --salida "$dir\c.csv") } }
foreach($h in 1,2,4,8,16){ $m=$r[$h]|Measure-Object -Min -Max; [string]::Format($ic,'{0},{1:f6},{2:f6},{3:f6}',$h,(Get-Mediana $r[$h]),$m.Minimum,$m.Maximum) }
"principal 1000 x 50, 16 hebras"
$env:OMP_NUM_THREADS='16'; $yo.ProcessorAffinity=[IntPtr]0xFFFF
& "$dir\calibrar.exe" --muestras 1000 --replicas 50 @cal --semilla 20261212 --salida "$dir\principal.csv"
$yo.ProcessorAffinity=$orig
