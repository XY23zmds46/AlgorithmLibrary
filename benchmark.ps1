param([ValidateRange(1,1000)][int]$Rounds=21)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    $flags=@('-std=c++20','-O2','-Icode')
    $macros=@('-Derase_edge_enable','-DinDegree_counter','-DoutDegree_counter')
    foreach($name in 'benchmark8','benchmark9','wait9') {
        g++ @flags "tests/$name.cpp" -o "build/$name.exe" -lpsapi
    }
    g++ @flags @macros -DGRAPH_ONLY9 tests/benchmark9.cpp -o build/blocks.exe -lpsapi
    g++ @flags @macros tests/wait9.cpp -o build/wait-all.exe
    'Round,Suite,Name,Ms,Checksum' | Set-Content build/times.csv
    foreach($i in 1..$Rounds) {
        foreach($name in 'benchmark8','benchmark9','blocks') {
            & "./build/$name.exe" $i | ForEach-Object {"$i,$name,$_"} | Add-Content build/times.csv
        }
    }
    'Round,Suite,Readers,ReadsPerSec,WriteP50ns,WriteP95ns,WriteP99ns' | Set-Content build/wait.csv
    foreach($i in 1..6) {
        $order=if($i%2) {'wait9','wait-all'} else {'wait-all','wait9'}
        foreach($name in $order) {
            & "./build/$name.exe" | ForEach-Object {"$i,$name,$_"} | Add-Content build/wait.csv
        }
    }
    if((Import-Csv build/wait.csv).Count -ne 60) {throw 'Incomplete wait samples'}
    $stats=Import-Csv build/times.csv | Group-Object Suite,Name | ForEach-Object {
        $s=@($_.Group | ForEach-Object {[double]$_.Ms} | Sort-Object)
        if($s.Count -ne $Rounds) {throw "Unexpected sample count for $($_.Name)"}
        $mid=[math]::Floor($s.Count/2)
        $median=if($s.Count%2) {$s[$mid]} else {($s[$mid-1]+$s[$mid])/2}
        [pscustomobject]@{Suite=$_.Group[0].Suite;Name=$_.Group[0].Name;MedianMs=$median;Samples=$s.Count}
    }
    $stats | Export-Csv build/summary.csv -NoTypeInformation
    $stats | Format-Table
} finally {Pop-Location}
