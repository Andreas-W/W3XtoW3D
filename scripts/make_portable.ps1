# make_portable.ps1 — build W3XToW3D Release and produce a self-contained,
# portable folder (Qt + plugins + VC++ runtime) plus a .zip.
#
# Bundles both the GUI (W3XToW3D.exe) and the headless CLI (w3x2w3d.exe).
#
# Usage:   pwsh -File scripts/make_portable.ps1 [-QtDir <path>] [-NoZip]
# Default QtDir: C:\Qt\6.8.3\msvc2022_64

param(
    [string]$QtDir = "C:\Qt\6.8.3\msvc2022_64",
    [switch]$NoZip
)

# Native tools (windeployqt, cmake) may print warnings to stderr; don't let that
# abort the script. We check exit codes explicitly instead.
$ErrorActionPreference = "Continue"
$root  = Split-Path -Parent $PSScriptRoot          # repo root
$build = Join-Path $root "build"
$dist  = Join-Path $root "dist"
$windeployqt = Join-Path $QtDir "bin\windeployqt.exe"

if (-not (Test-Path $windeployqt)) {
    Write-Error "windeployqt not found at $windeployqt. Pass -QtDir <your Qt install>."
    exit 1
}

Write-Host "==> Configuring + building Release..."
cmake -S $root -B $build -DCMAKE_PREFIX_PATH=$QtDir | Out-Null
cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { Write-Error "build failed"; exit 1 }

Write-Host "==> Staging dist/ ..."
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Path $dist | Out-Null
Copy-Item (Join-Path $build "Release\W3XToW3D.exe") $dist
Copy-Item (Join-Path $build "Release\w3x2w3d.exe")  $dist

Write-Host "==> Running windeployqt..."
# Deploy Qt against the GUI exe (pulls Qt6Core/Gui/Widgets + plugins). The CLI
# shares the same Qt6Core.dll, so it is covered by the same deployment.
& $windeployqt --release --compiler-runtime --no-translations (Join-Path $dist "W3XToW3D.exe")

Write-Host "==> Copying VC++ runtime DLLs..."
$crt = Get-ChildItem "C:\Program Files\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory -ErrorAction SilentlyContinue |
       Sort-Object FullName | Select-Object -Last 1
if ($crt) {
    foreach ($dll in "vcruntime140.dll","vcruntime140_1.dll","msvcp140.dll") {
        $src = Join-Path $crt.FullName $dll
        if (Test-Path $src) { Copy-Item $src $dist }
    }
} else {
    Write-Warning "VC++ redist folder not found; copying from System32 as fallback."
    foreach ($dll in "vcruntime140.dll","vcruntime140_1.dll","msvcp140.dll") {
        Copy-Item (Join-Path $env:SystemRoot "System32\$dll") $dist
    }
}

if (-not $NoZip) {
    $zip = Join-Path $root "W3XToW3D-portable.zip"
    Write-Host "==> Zipping -> $zip"
    if (Test-Path $zip) { Remove-Item -Force $zip }
    Compress-Archive -Path (Join-Path $dist "*") -DestinationPath $zip
}

Write-Host "Done. Portable build in: $dist"
