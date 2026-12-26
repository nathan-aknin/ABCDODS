#include <iostream>
#include <string>
#include <chrono>
#include <algorithm>

#include "Catalogue.h"
#include "utils.h"

using namespace std;
using namespace std::chrono;

bool haveSameIndexs(vector<int> v1, vector<int> v2) {
     if (v1.size() != v2.size()) {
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
    vector<int> v1,v2;

    for (int i = 0; i < stoi(argv[2]); ++i)
    {
        cout << "Calcul with Naive Cpu" << endl;
        auto start = steady_clock::now();
        naiveCpu(c.getSatellitesState(), stod(argv[3]), stod(argv[4]));
        auto end = steady_clock::now();
        v1 = showResult(c.getSatellitesState(), i, duration<double, std::milli>(end - start).count(), "Naive Cpu");

        c.resetCatalogue();

        cout << "Calcul with Optimized Cpu" << endl;
        start = steady_clock::now();
        optimizedCpu(c, stod(argv[3]), stod(argv[4]));
        end = steady_clock::now();
        v2 = showResult(c.getSatellitesState(), i, duration<double, std::milli>(end - start).count(), "Optimized Cpu");

        if(!haveSameIndexs(v1,v2)){
            cerr << "ERROR : Naive Cpu && Optimized Cpu give two differents answers !!!" << endl;
        }
    }

    return 0;
}