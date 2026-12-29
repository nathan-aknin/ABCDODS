/****************************************************************************************
 * File:        benchmark.h
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Types du benchmark (variantes, resultats, GpuTimer) et affichage du tableau.
 ****************************************************************************************/

#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <vector>

#if defined(__CUDACC__)
#include <cuda_runtime.h>
#endif

enum class Variant
{
    CPU_NAIVE,
    CPU_OPT,
    GPU_GLOBAL,
    GPU_SHARED
};

inline const char *variantName(Variant v)
{
    switch (v)
    {
    case Variant::CPU_NAIVE:
        return "CPU_NAIVE";
    case Variant::CPU_OPT:
        return "CPU_OPT";
    case Variant::GPU_GLOBAL:
        return "GPU_GLOBAL";
    case Variant::GPU_SHARED:
        return "GPU_SHARED";
    }
    return "UNKNOWN";
}

// Convertit un nom de variante (ex: "GPU_GLOBAL") ; false si inconnu.
inline bool parseVariant(const char *name, Variant &out)
{
    if (!name)
        return false;
    if (std::strcmp(name, "CPU_NAIVE") == 0)
        out = Variant::CPU_NAIVE;
    else if (std::strcmp(name, "CPU_OPT") == 0)
        out = Variant::CPU_OPT;
    else if (std::strcmp(name, "GPU_GLOBAL") == 0)
        out = Variant::GPU_GLOBAL;
    else if (std::strcmp(name, "GPU_SHARED") == 0)
        out = Variant::GPU_SHARED;
    else
        return false;
    return true;
}

// Meme ordre et meme reference (CPU_NAIVE) dans les deux builds ; GPU_SHARED
// sera ajoute quand broadphase_shared.cu sera implemente.
inline std::vector<Variant> availableVariants()
{
    std::vector<Variant> v;
    v.push_back(Variant::CPU_NAIVE);
    v.push_back(Variant::CPU_OPT);
#if defined(__CUDACC__)
    v.push_back(Variant::GPU_GLOBAL);
    v.push_back(Variant::GPU_SHARED);
#endif
    return v;
}

struct BenchResult
{
    Variant variant;
    double timeMs;  // moyenne par pas : host CPU, ou kernel GPU (GpuTimer)
    double wallMs;  // moyenne par pas : appel complet (GPU : H2D + memset + kernels + D2H)
    int collisions; // moyenne d'objets marques collided par pas
    bool ok;        // == set de reference
    double speedup; // temps reference / temps variante
};

#if defined(__CUDACC__)
struct GpuTimer
{
    cudaEvent_t startEvent;
    cudaEvent_t stopEvent;

    GpuTimer()
    {
        cudaEventCreate(&startEvent);
        cudaEventCreate(&stopEvent);
    }

    ~GpuTimer()
    {
        cudaEventDestroy(startEvent);
        cudaEventDestroy(stopEvent);
    }

    void begin()
    {
        cudaEventRecord(startEvent, 0);
    }

    double end()
    {
        cudaEventRecord(stopEvent, 0);
        cudaEventSynchronize(stopEvent);
        float ms = 0.0f;
        cudaEventElapsedTime(&ms, startEvent, stopEvent);
        return (double)ms;
    }
};
#endif

// La reference est toujours le premier element (ok affiche "ref").
inline void printResults(const std::vector<BenchResult> &results)
{
    std::printf("%-11s %10s %10s %11s %9s  %s\n",
                "variant", "time_ms", "wall_ms", "collisions", "speedup", "ok");
    for (std::size_t i = 0; i < results.size(); ++i)
    {
        const BenchResult &r = results[i];
        const char *okStr = (i == 0) ? "ref" : (r.ok ? "yes" : "NO");
        std::printf("%-11s %10.3f %10.3f %11d %9.2f  %s\n",
                    variantName(r.variant), r.timeMs, r.wallMs, r.collisions, r.speedup, okStr);
    }
}

// Driver complet du benchmark (lecture CSV, execution des variantes,
// verification, affichage et export Markdown optionnel). Retourne le code de
// sortie du programme : 0 si toutes les variantes concordent, 1 sinon.
int runBenchmark(const char *csvPath, int nbStep, double dt, double trigger,
                 bool verbose, const char *mdOut, const Variant *only = nullptr,
                 bool hashDiag = false);

// Ecrit les resultats en tableau Markdown ; retourne false si le fichier ne
// peut pas etre ouvert.
inline bool writeResultsMarkdown(const char *path, const char *header,
                                 const std::vector<BenchResult> &results)
{
    std::ofstream f(path);
    if (!f)
        return false;
    f << "# " << header << "\n\n";
    f << "| variant | time_ms | wall_ms | collisions | speedup | ok |\n|---|---|---|---|---|---|\n";
    for (std::size_t i = 0; i < results.size(); ++i)
    {
        const BenchResult &r = results[i];
        f << "| " << variantName(r.variant) << " | " << std::fixed << std::setprecision(3) << r.timeMs
          << " | " << r.wallMs << " | " << r.collisions << " | " << std::setprecision(2) << r.speedup
          << " | " << ((i == 0) ? "ref" : (r.ok ? "yes" : "NO")) << " |\n";
    }
    return true;
}

#endif // BENCHMARK_H
