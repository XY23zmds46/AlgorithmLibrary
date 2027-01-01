$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
Push-Location "$PSScriptRoot/.."
try {
    g++ -std=c++20 -Icode -fsyntax-only tests/private9.cpp 2> build/private9.log
    if(!$LASTEXITCODE) {throw 'Expected access errors'}
    $errors=Select-String -Path build/private9.log -Pattern 'error:'
    foreach($name in 'PrivateGraphContent','PrivateMathsContent','PrivateSequenceContent','PrivateDisplayContent','PrivateFastioInput') {
        if(!($errors.Line -match "$name.*private within this context")) {throw "Missing access error $name"}
    }
    if($errors.Count -ne 5) {throw 'Unexpected diagnostics'}
    Write-Output 'Private access checks passed'
} finally {Pop-Location}
