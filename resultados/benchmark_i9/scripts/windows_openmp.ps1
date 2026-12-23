$env:PATH='C:\msys64\ucrt64\bin;'+$env:PATH
$dir=$PSScriptRoot; $ic=[Globalization.CultureInfo]::InvariantCulture
$yo=[Diagnostics.Process]::GetCurrentProcess(); $orig=$yo.ProcessorAffinity
$masc=@{1=0x4;2=0x14;4=0x154;8=0x5555;16=0xFFFF}
foreach($anios in 50,200){ $r=@{}; foreach($h in 1,2,4,8,16){$r[$h]=@()}
  for($i=0;$i -lt 3;$i++){ foreach($h in 1,2,4,8,16){ $env:OMP_NUM_THREADS="$h"; $yo.ProcessorAffinity=[IntPtr]$masc[$h]
    $o=& "$dir\simular.exe" --filas 256 --cols 256 --anios $anios --inicial uniforme --salida "$dir\t"
    $r[$h]+=[double]::Parse(($o|Select-String 't_total=([\d.]+)').Matches[0].Groups[1].Value,$ic) } }
  $b=($r[1]|Sort-Object)[1]; $L=@('hebras,anios,tiempo_s,min_s,max_s,speedup,eficiencia')
  foreach($h in 1,2,4,8,16){ $v=$r[$h]|Sort-Object; $L+=[string]::Format($ic,'{0},{1},{2:f6},{3:f6},{4:f6},{5:f4},{6:f4}',$h,$anios,$v[1],$v[0],$v[2],($b/$v[1]),($b/$v[1]/$h)) }
  $L|Set-Content "$dir\openmp_windows_${anios}_anios.csv" -Encoding ascii; $L }
$yo.ProcessorAffinity=$orig
