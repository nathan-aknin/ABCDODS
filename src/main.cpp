#include <iostream>
#include <string>
#include <chrono>
#include <algorithm>

#include "Catalogue.h"
#include "utils.h"
#include "types.h"

using namespace std;
using namespace std::chrono;

bool haveSameIndexs(vector<int> v1, vector<int> v2)
{
    if (v1.size() != v2.size())
    {
        return false;
    }

    sort(v1.begin(), v1.end());
    sort(v2.begin(), v2.end());

    return v1 == v2;
}

vector<int> showResult(vector<SatelliteState> &sStates, int step, double elapsedTime, string algo)
{
    cout << "=====================" << endl;
    cout << "==========" << step + 1 << "==========" << endl;
    cout << "Algorithm : " << algo << endl;
    cout << "Number of satellites : " << sStates.size() << endl;
    cout << "Elapsed Time : " << elapsedTime << "ms" << endl;
    cout << "Indexs Collisions : ";

    bool isFirst = true;
    SatelliteState sState;
    vector<int> indexs;

    for (long unsigned int i = 0; i < sStates.size(); ++i)
    {
        sState = sStates[i];
        if (sState.collided)
        {
            if (!isFirst)
            {
                cout << ",";
            }
            isFirst = false;
            cout << sState.id;
            indexs.push_back(sState.id);
        }
    }
    cout << endl;
    cout << "=====================" << endl;

    return indexs;
}

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        cerr << "Usage : main csvFile nbStep timeBetween2Steps(in s) trigger(in km)" << endl;
        return -1;
    }

    Catalogue c = Catalogue(argv[1]);
    int nbStep = stoi(argv[2]);
    double elapsedTime = stod(argv[3]);
    double trigger = stod(argv[4]);
    vector<int> v1, v2, v3;

    BroadPhaseParams gpuParams;
    gpuParams.n = static_cast<int>(c.getSatellitesState().size());
    gpuParams.trigger = trigger;
    gpuParams.tableSize = static_cast<uint32_t>(RATIO_SIZE_HASH_TABLE_NB_SATELLITES * gpuParams.n);

    for (int i = 0; i < nbStep; ++i)
    {
        cout << "Calcul with Naive Cpu" << endl;
        auto start = steady_clock::now();
        naiveCpu(c.getSatellitesState(), elapsedTime, trigger);
        auto end = steady_clock::now();
        v1 = showResult(c.getSatellitesState(), i, duration<double, std::milli>(end - start).count(), "Naive Cpu");

        c.resetCatalogue();

        #if !defined(__CUDACC__)
        cout << "Calcul with Optimized Cpu" << endl;
        start = steady_clock::now();
        optimizedCpu(c, elapsedTime, trigger);
        end = steady_clock::now();
        v2 = showResult(c.getSatellitesState(), i, duration<double, std::milli>(end - start).count(), "Optimized Cpu");

        if (!haveSameIndexs(v1, v2))
        {
            cerr << "ERROR : Naive Cpu && Optimized Cpu give two differents answers !!!" << endl;
        }
        #endif

        #if defined(__CUDACC__)
        c.resetCatalogue();

        cout << "Calcul with Basic Gpu" << endl;
        start = steady_clock::now();
        broadphaseGlobal(c.getSatellitesState(), gpuParams, elapsedTime);
        end = steady_clock::now();

        v3 = showResult(c.getSatellitesState(), i, duration<double, std::milli>(end - start).count(), "Basic Gpu");

        if (!haveSameIndexs(v1, v3))
        {
            cerr << "ERROR : Naive Cpu && Basic Gpu give two differents answers !!!" << endl;
        }
        #endif
    }

    return 0;
}