/****************************************************************************************
 * File:        main.cpp
 * Authors:     naknin, elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Point d'entree : parsing des arguments et lancement du benchmark.
 ****************************************************************************************/

#include <iostream>
#include <string>

#include "benchmark.h"

using namespace std;

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        cerr << "Usage : main csvFile nbStep timeBetween2Steps(in s) trigger(in km) [-v|--verbose] [--csv out.md]" << endl;
        return 1;
    }

    bool verbose = false;
    const char *mdOut = nullptr;
    for (int a = 5; a < argc; ++a)
    {
        string arg = argv[a];
        if (arg == "-v" || arg == "--verbose")
            verbose = true;
        else if (arg == "--csv" && a + 1 < argc)
            mdOut = argv[++a];
        else
        {
            cerr << "Unknown option: " << arg << endl;
            return 1;
        }
    }

    return runBenchmark(argv[1], stoi(argv[2]), stod(argv[3]), stod(argv[4]), verbose, mdOut);
}
