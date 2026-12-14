# Build standalone executables for every variant and the benchmark.
# Usage: .\build.ps1 [-Arch sm_86] [-OutDir build]
#
# Everything is compiled with nvcc, including conv_ref.cpp: g++ and cl.exe
# (used by nvcc) are not ABI-compatible on Windows, so mixing them fails at link.
# cl.exe is expected to be on PATH.

param(
    [string]$Arch = "sm_86",
    [string]$OutDir = "build"
)

$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$sources = @(
    ...
)

# Standalone executables: each source keeps its own main.
foreach ($src in $sources) {
    if (-not (Test-Path $src)) { throw "missing source: $src" }
    $name = [IO.Path]::GetFileNameWithoutExtension($src)
    nvcc "-arch=$Arch" -I include -o "$OutDir/$name.exe" $src
    if ($LASTEXITCODE -ne 0) { throw "build failed: $src" }
}

# Benchmark: same sources without their main, linked with bench.cu.
$objs = @()
foreach ($src in $sources + "src/bench.cu") {
    $name = [IO.Path]::GetFileNameWithoutExtension($src)
    $obj = "$OutDir/$name.obj"
    nvcc "-arch=$Arch" -DCONV_NO_MAIN -I include -c $src -o $obj
    if ($LASTEXITCODE -ne 0) { throw "build failed: $src" }
    $objs += $obj
}

nvcc "-arch=$Arch" @objs -o "$OutDir/bench.exe"
if ($LASTEXITCODE -ne 0) { throw "link failed: $OutDir/bench.exe" }

Write-Host "done: $OutDir/bench.exe"
