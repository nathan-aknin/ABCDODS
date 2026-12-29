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
        cerr << "Usage : main csvFile nbStep timeBetween2Steps(in s) trigger(in km) [-v|--verbose] [--csv out.md] [--only variant] [--hash-diag]" << endl;
        return 1;
    }

    bool verbose = false;
    bool hashDiag = false;
    bool hasOnly = false;
    Variant only{};
    const char *mdOut = nullptr;
    for (int a = 5; a < argc; ++a)
    {
        string arg = argv[a];
        if (arg == "-v" || arg == "--verbose")
            verbose = true;
        else if (arg == "--csv" && a + 1 < argc)
            mdOut = argv[++a];
        else if (arg == "--hash-diag")
            hashDiag = true;
        else if (arg == "--only" && a + 1 < argc)
        {
            if (!parseVariant(argv[++a], only))
            {
                cerr << "Unknown variant: " << argv[a] << endl;
                return 1;
            }
            hasOnly = true;
        }
        else
        {
            cerr << "Unknown option: " << arg << endl;
            return 1;
        }
    }

    return runBenchmark(argv[1], stoi(argv[2]), stod(argv[3]), stod(argv[4]), verbose, mdOut,
                        hasOnly ? &only : nullptr, hashDiag);
}
