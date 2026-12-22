#include <iostream>
#include <string>
#include <chrono>

#include "Catalogue.h"
#include "utils.h"

using namespace std;
using namespace std::chrono;

void showResult(vector<SatelliteState> &sStates, int step, double elapsedTime)
{
    cout << "=====================" << endl;
    cout << "==========" << step + 1 << "==========" << endl;
    cout << "Number of satellites : " << sStates.size() << endl;
    cout << "Elapsed Time : " << elapsedTime << "ms" << endl;
    cout << "Indexs Collisions : ";

    bool isFirst = true;
    SatelliteState sState;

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
            cout << i;
        }
    }
    cout << endl;
    cout << "=====================" << endl;
}

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        cerr << "Usage : main csvFile nbStep timeBetween2Steps(in s) trigger(in km)" << endl;
        return -1;
    }

    Catalogue c = Catalogue(argv[1]);

    for (int i = 0; i < stoi(argv[2]); ++i)
    {
        auto start = steady_clock::now();
        naiveCpu(c.getSatellitesState(), stod(argv[3]), stod(argv[4]));
        auto end = steady_clock::now();
        showResult(c.getSatellitesState(), i, duration<double, std::milli>(end - start).count());
    }

    return 0;
}