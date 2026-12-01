# Unpack an smg SDK zip somewhere it was never built and build test/consumer against it.
# usage: scripts/check_sdk.ps1 <smg-*-win64.zip>; needs an MSVC environment (msvc-dev-cmd / vcvars).
# The gui-labelled tests need an OpenGL context; SMG_SDK_SKIP_GUI=1 skips them (e.g. GPU-less CI runners).
param([Parameter(Mandatory)][string]$Zip)
$ErrorActionPreference = 'Stop'

$zip = (Resolve-Path $Zip).Path
$src = (Resolve-Path (Join-Path $PSScriptRoot '..\test\consumer')).Path
$tmp = Join-Path ([IO.Path]::GetTempPath()) "smg-check-$([guid]::NewGuid())"
try {
    Expand-Archive -Path $zip -DestinationPath $tmp
    $tops = @(Get-ChildItem $tmp -Directory)
    if ($tops.Count -ne 1) { throw "check_sdk: expected one top-level dir in $zip, got $($tops.Count)" }
    $prefix = $tops[0].FullName

    $generator = @()
    if (Get-Command ninja -ErrorAction SilentlyContinue) { $generator = @('-G', 'Ninja') }

    cmake -S $src -B "$tmp\build" @generator -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$prefix"
    if ($LASTEXITCODE -ne 0) { throw "configure exited $LASTEXITCODE" }
    cmake --build "$tmp\build" --config Release
    if ($LASTEXITCODE -ne 0) { throw "build exited $LASTEXITCODE" }

    # no RUNPATH on Windows: a consumer puts the SDK's bin on PATH or copies the DLLs
    $env:PATH = "$prefix\bin;$env:PATH"
    ctest --test-dir "$tmp\build" -C Release -LE gui --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "ctest exited $LASTEXITCODE" }
    if ($env:SMG_SDK_SKIP_GUI -eq '1') {
        Write-Host "check_sdk: SMG_SDK_SKIP_GUI=1, gui tests skipped"
    } else {
        ctest --test-dir "$tmp\build" -C Release -L gui --output-on-failure
        if ($LASTEXITCODE -ne 0) { throw "ctest (gui) exited $LASTEXITCODE" }
    }
} finally {
    Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
}
