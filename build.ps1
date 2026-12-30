# Build the CUDA + CPU reference executable.
# Usage: .\build.ps1 [-Arch sm_86] [-OutDir bin]
#
# CPU_OPT (OpenMP) is compiled in both builds; OpenMP is enabled on the MSVC
# host via -Xcompiler=/openmp:llvm (needed for atomic write) so nvcc honors
# the #pragma omp directives.
# -x cu compiles the .cpp files as CUDA so __CUDACC__ enables the GPU path.

param(
    [string]$Arch = "sm_86",
    [string]$OutDir = "bin"
)

$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$sources = @(
    "src/benchmark.cpp",
    "src/main.cpp",
    "src/Catalogue.cpp",
    "src/naive_cpu.cpp",
    "src/optimized_cpu.cpp",
    "src/broadphase_common.cu",
    "src/broadphase_global.cu",
    "src/broadphase_shared.cu",
    "src/hash_diag.cu"
)

foreach ($src in $sources) {
    if (-not (Test-Path $src)) { throw "missing source: $src" }
}

nvcc "-arch=$Arch" -std=c++17 "-Xcompiler=/openmp:llvm" -x cu -I include -o "$OutDir/main.exe" @sources
if ($LASTEXITCODE -ne 0) { throw "build failed: main" }

Write-Host "done: $OutDir/main.exe"
