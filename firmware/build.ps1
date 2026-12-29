param(
    [string]$KeilRoot = $env:KEIL_ROOT
)

$ErrorActionPreference = 'Stop'
if (!$KeilRoot) { throw 'Set KEIL_ROOT or pass -KeilRoot pointing to the folder containing C51' }
$compilerBin = Join-Path $KeilRoot 'C51\BIN'
$includeDir = Join-Path $KeilRoot 'C51\INC'
foreach ($tool in @('C51.exe', 'BL51.EXE', 'OH51.EXE')) {
    if (-not (Test-Path -LiteralPath (Join-Path $compilerBin $tool))) {
        throw "Missing C51 tool: $compilerBin\$tool"
    }
}

Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path 'Objects', 'Listings' -Force | Out-Null
    # A failed rebuild must not leave a previous firmware looking current.
    $outputHex = 'Objects\A3_Circle_V6A.hex'
    if (Test-Path -LiteralPath $outputHex) { Remove-Item -LiteralPath $outputHex }
    $log = Join-Path $PSScriptRoot 'Objects\build.log'
    Set-Content -LiteralPath $log -Value "Keil C51 build: $(Get-Date -Format o)" -Encoding UTF8
    foreach ($unit in @('main', 'nec', 'control')) {
        $messages = & (Join-Path $compilerBin 'C51.exe') "$unit.c" "OBJECT(Objects\$unit.obj)" "PRINT(Listings\$unit.lst)" "INCDIR($includeDir)" 'OPTIMIZE(11,SIZE)' 'DEBUG' 'OBJECTEXTEND' 2>&1
        $toolExit = $LASTEXITCODE
        $messages | Tee-Object -FilePath $log -Append
        if ($toolExit -ne 0) { throw "C51 failed for $unit.c (exit $toolExit). See $log" }
    }
    $messages = & (Join-Path $compilerBin 'BL51.EXE') 'Objects\main.obj,Objects\nec.obj,Objects\control.obj' 'TO' 'Objects\A3_Circle_V6A' 'RAMSIZE(256)' 'PRINT(Listings\A3_Circle_V6A.m51)' 2>&1
    $toolExit = $LASTEXITCODE
    $messages | Tee-Object -FilePath $log -Append
    if ($toolExit -ne 0) { throw "BL51 failed (exit $toolExit). See $log" }
    $messages = & (Join-Path $compilerBin 'OH51.EXE') 'Objects\A3_Circle_V6A' 'HEXFILE(Objects\A3_Circle_V6A.hex)' 2>&1
    $toolExit = $LASTEXITCODE
    $messages | Tee-Object -FilePath $log -Append
    if ($toolExit -ne 0) { throw "OH51 failed (exit $toolExit). See $log" }
    $digest = [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([IO.File]::ReadAllBytes((Join-Path $PSScriptRoot $outputHex)))).Replace("-", "")
    Write-Output "HEX SHA256 $digest"
    if ($digest -ne '7B997FA9F6A1A1C1F4ECAFF75DD54921953124EA0DE7B1C9DCF0AB1994C96F3C') {
        throw 'HEX differs from the archived V6A. Check compiler version and flags before use.'
    }
}
finally {
    Pop-Location
}
