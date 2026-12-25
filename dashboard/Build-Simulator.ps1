param([string]$ZigPath)
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$build = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$sources = Get-ChildItem -LiteralPath (Join-Path $project 'src') -Filter '*.cpp' |
    Where-Object Name -ne 'experiments.cpp' |
    ForEach-Object FullName
$binary = Join-Path $build 'os_sim.exe'

if (-not $ZigPath) {
    $ZigPath = (Get-Command zig -ErrorAction SilentlyContinue).Source
}

if ($ZigPath) {
    & $ZigPath c++ -std=c++20 -O2 -static @sources -o $binary
} elseif (Get-Command g++ -ErrorAction SilentlyContinue) {
    & g++ -std=c++20 -O2 -static @sources -o $binary
} else {
    throw 'Put Zig or g++ on PATH, or pass the Zig executable with -ZigPath.'
}

if ($LASTEXITCODE -ne 0) { throw "C++ build failed with exit code $LASTEXITCODE." }


