#include <iostream>
#include <string>

#include "Catalogue.h"

using namespace std;

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        cerr << "Usage : main csvFile trigger" << endl;
        return -1;
    }

    Catalogue c = Catalogue(argv[1]);

    cout << "TEST CATALOGUE" << endl;

    SatelliteMeta smet = c.getSatellitesMeta().at(0);
    SatelliteState sstate = c.getSatellitesState().at(0);

    cout << smet.objectId << "," << smet.objectId << "," << smet.regime << "," << smet.source << "," << sstate.x << "," << sstate.y << "," << sstate.z << "," << sstate.vx << "," << sstate.vy << "," << sstate.vz << endl;

    return 0;
}