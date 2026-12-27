# Build the CUDA + reference CPU executable.
# Usage: .\build.ps1 [-Arch sm_86] [-OutDir build]
#
# optimized_cpu.cpp (GCC <parallel/algorithm> + OpenMP) is built separately
# with g++ and is intentionally NOT part of this target.
# -x cu compiles the .cpp files as CUDA so __CUDACC__ enables the GPU path.

param(
    [string]$Arch = "sm_86",
    [string]$OutDir = "build"
)

$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$sources = @(
    "src/main.cpp",
    "src/Catalogue.cpp",
    "src/naive_cpu.cpp",
    "src/propagate.cu",
    "src/broadphase_global.cu"
)

foreach ($src in $sources) {
    if (-not (Test-Path $src)) { throw "missing source: $src" }
}

nvcc "-arch=$Arch" -std=c++17 -x cu -o "$OutDir/main.exe" @sources
if ($LASTEXITCODE -ne 0) { throw "build failed: main" }

Write-Host "done: $OutDir/main.exe"
