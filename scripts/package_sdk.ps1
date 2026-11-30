# Stage a built tree's install plus its vcpkg deps into <out>\smg-<ver>-win64.zip (+ .sha256).
# usage: scripts/package_sdk.ps1 <build-dir> <out-dir> <vcpkg installed\x64-windows dir>; last output line is the zip path.
param(
    [Parameter(Mandatory)][string]$Build,
    [Parameter(Mandatory)][string]$Out,
    [Parameter(Mandatory)][string]$VcpkgInstalled
)
$ErrorActionPreference = 'Stop'

$build = (Resolve-Path $Build).Path
$vcpkg = (Resolve-Path $VcpkgInstalled).Path
New-Item -ItemType Directory -Force $Out | Out-Null
$out = (Resolve-Path $Out).Path

$match = Select-String -Path "$build\CMakeCache.txt" -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(.+)$'
if (-not $match) { throw "package_sdk: no CMAKE_PROJECT_VERSION in $build\CMakeCache.txt" }
$version = $match.Matches[0].Groups[1].Value
$name = "smg-$version-win64"

$stage = Join-Path ([IO.Path]::GetTempPath()) "smg-sdk-$([guid]::NewGuid())"
$root = Join-Path $stage $name
try {
    cmake --install $build --prefix $root --config Release | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "cmake --install exited $LASTEXITCODE" }

    # no distro on Windows: ship SDL2 to compile and link against (Sdl2Application's headers include it)
    # and every DLL the libs and plugins load
    Copy-Item -Recurse "$vcpkg\include\SDL2" "$root\include\SDL2"
    Copy-Item "$vcpkg\lib\SDL2.lib" "$root\lib\"
    Copy-Item "$vcpkg\bin\*.dll" "$root\bin\"

    $licenses = New-Item -ItemType Directory -Force "$root\share\licenses\vcpkg"
    Get-ChildItem "$vcpkg\share" -Directory | ForEach-Object {
        $copyright = Join-Path $_.FullName 'copyright'
        if (Test-Path $copyright) { Copy-Item $copyright (Join-Path $licenses "$($_.Name).txt") }
    }

    $zip = Join-Path $out "$name.zip"
    Compress-Archive -Path $root -DestinationPath $zip -Force
    # sha256sum format so `sha256sum -c` verifies it on any platform
    $hash = (Get-FileHash -Algorithm SHA256 $zip).Hash.ToLower()
    [IO.File]::WriteAllText("$zip.sha256", "$hash  $name.zip`n")
    Write-Output $zip
} finally {
    Remove-Item -Recurse -Force $stage -ErrorAction SilentlyContinue
}
