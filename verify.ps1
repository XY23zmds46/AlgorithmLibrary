# PowerShell 7.3+ with MinGW-w64 GCC
param([switch]$Full)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    $flags=@('-std=c++20','-pedantic-errors','-Icode','-D_GLIBCXX_ASSERTIONS')
    function Test-LibraryCase([string]$name,[string[]]$options,[string]$source=$name) {
        $files=@("tests/$source.cpp")
        if($source -eq 'regression') {$files+='tests/extended.cpp'}
        g++ @flags @options @files -o "build/$name.exe"
        & "./build/$name.exe"
        Write-Output "PASS $name"
    }
    g++ -dumpfullversion
    foreach($file in Get-ChildItem code/*.h) {
        g++ @flags -x c++ -fsyntax-only $file.FullName
        Write-Output "PASS $($file.Name)"
    }
    & ./tests/private9.ps1
    Test-LibraryCase mci @('-D_GLIBCXX_DEBUG')
    foreach($case in 'regression','macros','unlocked','round2','round3','round4','round5','round6','round7','round8','round9','concurrency','lifetime4','lifetime7','stress3') {
        $options=@('-O2')
        if($case -in 'round2','round3') {$options+='-Wl,--stack,262144'}
        Test-LibraryCase $case $options
    }
    $example=[regex]::Match((Get-Content README.md -Raw),'(?ms)^```cpp\r?\n(.*?)^```\r?$')
    if(!$example.Success) {throw 'README example missing'}
    Set-Content build/example.cpp $example.Groups[1].Value -Encoding utf8
    g++ @flags build/example.cpp -o build/example.exe
    if(((& ./build/example.exe) -join "`n") -cne '1 abab') {throw 'Example output mismatch'}
    Write-Output 'PASS example'
    if($Full) {
        $macros=@('-Derase_edge_enable','-DinDegree_counter','-DoutDegree_counter')
        foreach($case in 'round8','round9') {
            foreach($m in $macros) {Test-LibraryCase "$case$m" @('-O2',$m) $case}
            Test-LibraryCase "$case-all" (@('-O2')+$macros) $case
        }
        $debug=@('-O1','-D_GLIBCXX_DEBUG','-fsanitize=undefined','-fsanitize-undefined-trap-on-error')
        Test-LibraryCase 'round9-debug-all' ($debug+$macros) 'round9'
        foreach($case in 'round3','round4','lifetime4','lifetime7','round7','round8','round9','concurrency') {
            Test-LibraryCase "$case-debug" $debug $case
        }
    }
    Write-Output 'All checks passed.'
} finally {Pop-Location}
