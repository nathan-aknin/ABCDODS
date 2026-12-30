/****************************************************************************************
 * File:        benchmark.cpp
 * Authors:     naknin, elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Driver du benchmark : charge le catalogue, execute chaque variante sur
 *    nbStep pas, verifie les resultats et affiche le tableau.
 ****************************************************************************************/

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

#include "Catalogue.h"
#include "benchmark.h"
#include "broadphase.h"
#include "const.h"
#include "cpu.h"
#include "verify.h"

#if defined(__CUDACC__)
#include "gpu_context.cuh"
#endif

using namespace std;
using namespace std::chrono;

// Retourne le temps kernel (>= 0) pour les variantes GPU, -1 pour les CPU
// (chronometrees par l'appelant avec steady_clock).
#if defined(__CUDACC__)
static double runVariant(Variant v, Catalogue &c, BroadPhaseParams gpuParams, GpuContext &ctx,
                         double elapsedTime, double trigger)
{
    switch (v)
    {
    case Variant::CPU_NAIVE:
        naiveCpu(c.getSatellitesState(), elapsedTime, trigger);
        return -1.0;
    case Variant::CPU_OPT:
        optimizedCpu(c, elapsedTime, trigger);
        return -1.0;
    case Variant::GPU_GLOBAL:
        return broadphaseGlobal(ctx, c.getSatellitesState(), gpuParams, elapsedTime);
    case Variant::GPU_SHARED:
        return broadphaseShared(ctx, c.getSatellitesState(), gpuParams, elapsedTime);
    }
    return -1.0;
}
#else
static double runVariant(Variant v, Catalogue &c, BroadPhaseParams gpuParams,
                         double elapsedTime, double trigger)
{
    (void)gpuParams;
    switch (v)
    {
    case Variant::CPU_NAIVE:
        naiveCpu(c.getSatellitesState(), elapsedTime, trigger);
        return -1.0;
    case Variant::CPU_OPT:
        optimizedCpu(c, elapsedTime, trigger);
        return -1.0;
    case Variant::GPU_GLOBAL:
    case Variant::GPU_SHARED:
        return -1.0;
    }
    return -1.0;
}
#endif

int runBenchmark(const char *csvPath, int nbStep, double dt, double trigger,
                 bool verbose, const char *mdOut, const Variant *only, bool hashDiag)
{
    if (nbStep <= 0 || trigger <= 0.0)
    {
        cerr << "nbStep and trigger must be > 0" << endl;
        return 1;
    }

    vector<Variant> variants = availableVariants();
    if (only)
    {
        if (find(variants.begin(), variants.end(), *only) == variants.end())
        {
            cerr << "Variant " << variantName(*only) << " unavailable in this build" << endl;
            return 1;
        }
        variants.assign(1, *only);
    }

    Catalogue c = Catalogue(csvPath);
    if (c.getSatellitesState().empty())
    {
        cerr << "empty catalogue: " << csvPath << endl;
        return 1;
    }

    if (hashDiag)
    {
#if defined(__CUDACC__)
        diagnoseHash(c.getSatellitesState(), trigger);
        return 0;
#else
        cerr << "hash diagnostic requires the CUDA build (build.ps1)" << endl;
        return 1;
#endif
    }

    BroadPhaseParams gpuParams;
    gpuParams.n = static_cast<int>(c.getSatellitesState().size());
    gpuParams.trigger = trigger;
    gpuParams.tableSize = static_cast<uint32_t>(RATIO_SIZE_HASH_TABLE_NB_SATELLITES * gpuParams.n);
    gpuParams.numBlocks = (gpuParams.tableSize + BLOCK_SIZE - 1) / BLOCK_SIZE;

#if defined(__CUDACC__)
    GpuContext gpuCtx{};
    gpuCtx.alloc(gpuParams);
#endif

#if defined(__CUDACC__)
    // Warm-up non chronometre : charge les kernels et le contexte CUDA.
    for (Variant v : variants)
        if (v == Variant::GPU_GLOBAL || v == Variant::GPU_SHARED)
        {
            c.resetCatalogue();
            runVariant(v, c, gpuParams, gpuCtx, dt, trigger);
        }
    c.resetCatalogue();
#endif

    const size_t nv = variants.size();
    vector<BenchResult> results(nv);
    for (size_t k = 0; k < nv; ++k)
    {
        results[k].variant = variants[k];
        results[k].timeMs = 0.0;
        results[k].wallMs = 0.0;
        results[k].collisions = 0;
        results[k].ok = true;
        results[k].speedup = 0.0;
    }

    for (int step = 0; step < nbStep; ++step)
    {
        vector<SatelliteState> refStates;

        for (size_t k = 0; k < nv; ++k)
        {
            Variant v = variants[k];
            c.resetCatalogue();

            auto start = steady_clock::now();
#if defined(__CUDACC__)
            double kernelMs = runVariant(v, c, gpuParams, gpuCtx, dt, trigger);
#else
            double kernelMs = runVariant(v, c, gpuParams, dt, trigger);
#endif
            auto end = steady_clock::now();

            double wallMs = duration<double, milli>(end - start).count();
            // GPU : temps kernel (GpuTimer, hors copies), CPU : temps host.
            double ms = (kernelMs >= 0.0) ? kernelMs : wallMs;
            const vector<SatelliteState> &states = c.getSatellitesState();
            int collided = countCollided(states);
            results[k].timeMs += ms;
            results[k].wallMs += wallMs;
            results[k].collisions += collided;

            const char *okStr = "ref";
            if (k == 0)
            {
                refStates = states;
            }
            else
            {
                vector<uint32_t> diff;
                bool same = sameCollidedSet(refStates, states, &diff);
                results[k].ok = results[k].ok && same;
                okStr = same ? "yes" : "NO";
                if (!same)
                {
                    cerr << "MISMATCH " << variantName(v) << " step=" << step + 1 << " diff=";
                    for (size_t d = 0; d < diff.size() && d < 10; ++d)
                        cerr << (d ? "," : "") << diff[d];
                    if (diff.size() > 10)
                        cerr << ",...";
                    cerr << endl;
                }
            }

            if (verbose)
            {
                cout << "step=" << step + 1 << " variant=" << variantName(v)
                     << " time_ms=" << fixed << setprecision(3) << ms;
                if (kernelMs >= 0.0)
                    cout << " wall_ms=" << wallMs;
                cout << " coll=" << collided << " ok=" << okStr << endl;
            }
        }

        // Vraie propagation multi-pas : le pas suivant repart des positions du
        // pas courant (reference), avec les drapeaux de collision remis a zero.
        for (SatelliteState &s : refStates)
            s.collided = 0;
        c.getSatellitesStateBackup() = refStates;
    }
#if defined(__CUDACC__)
    gpuCtx.freeAll();
#endif

    const double refMs = results[0].timeMs / nbStep;
    for (size_t k = 0; k < nv; ++k)
    {
        results[k].timeMs /= nbStep;
        results[k].wallMs /= nbStep;
        results[k].collisions = static_cast<int>(llround(static_cast<double>(results[k].collisions) / nbStep));
        results[k].ok = (k == 0) ? true : results[k].ok;
        results[k].speedup = (k == 0) ? 1.0 : (results[k].timeMs > 0.0 ? refMs / results[k].timeMs : 0.0);
    }

    ostringstream header;
    header << "dataset=" << std::filesystem::path(csvPath).filename().string()
           << " n=" << gpuParams.n
           << " trigger=" << trigger
           << " steps=" << nbStep
           << " dt=" << dt << "s";

    cout.unsetf(ios::floatfield);
    cout << header.str() << endl;
    printResults(results);

    if (mdOut && *mdOut && !writeResultsMarkdown(mdOut, header.str().c_str(), results))
        cerr << "WARNING: cannot write " << mdOut << endl;

    bool allOk = true;
    for (size_t k = 1; k < nv; ++k)
        allOk = allOk && results[k].ok;
    return allOk ? 0 : 1;
}
