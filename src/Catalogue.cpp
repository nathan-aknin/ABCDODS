/****************************************************************************************
 * File:        Catalogue.cpp
 * Author:      elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Realisation de la classe Catalogue : chargement du CSV, etat des objets
 *    et table de hachage de la grille.
 ****************************************************************************************/

//---------- Réalisation de la classe <Catalogue> (fichier Catalogue.cpp) ------------

//---------------------------------------------------------------- INCLUDE

//-------------------------------------------------------- Include système
using namespace std;
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

//------------------------------------------------------ Include personnel
#include "Catalogue.h"
#include "const.h"

//------------------------------------------------------------- Constantes

//----------------------------------------------------------------- PUBLIC

//----------------------------------------------------- Méthodes publiques
vector<SatelliteMeta> &Catalogue::getSatellitesMeta()
{
    return satellitesMeta;
}

vector<SatelliteState> &Catalogue::getSatellitesState()
{
    return satellitesState;
}

int Catalogue::getCellStart(uint32_t hash)
{
    return cellStart[hash];
}

int Catalogue::getCellEnd(uint32_t hash)
{
    return cellEnd[hash];
}

vector<int> &Catalogue::getVectorCellStart()
{
    return cellStart;
}

vector<int> &Catalogue::getVectorCellEnd()
{
    return cellEnd;
}

void Catalogue::initialiseHashTable()
{
    // Un step precedent a pu laisser des bornes sur des buckets devenus vides.
    fill(cellStart.begin(), cellStart.end(), -1);
    fill(cellEnd.begin(), cellEnd.end(), -1);
    if (satellitesState.empty())
        return;

    const uint32_t noHash = UINT32_MAX;
    uint32_t lastHash = noHash;
    for (long unsigned int i = 0; i < satellitesState.size(); ++i)
    {
        SatelliteState s = satellitesState[i];
        if (lastHash != s.hash)
        {
            if (lastHash != noHash)
            {
                cellEnd[lastHash] = i;
            }
            lastHash = s.hash;
            cellStart[lastHash] = i;
        }
    }
    cellEnd[lastHash] = satellitesState.size();
}

void Catalogue::resetCatalogue(){
    satellitesState = satellitesStateBackup;
}

void Catalogue::saveSatellites(){
    satellitesStateBackup = satellitesState;
}

vector<SatelliteState>& Catalogue::getSatellitesStateBackup(){
    return satellitesStateBackup;
}

//-------------------------------------------- Constructeurs - destructeur
Catalogue::Catalogue(string csvFile)
{
    ifstream file(csvFile);
    if (!file.is_open())
    {
        throw runtime_error("cannot open CSV: " + csvFile);
    }

    string line;
    // header
    getline(file, line);

    Satellite sat;
    int index = 0;

    while (getline(file, line))
    {
        if (line.empty())
            continue;
        sat = handleLine(line, index);
        satellitesMeta.push_back(sat.metadata);
        satellitesState.push_back(sat.state);
        ++index;
    }

    cellStart.assign(satellitesState.size() * RATIO_SIZE_HASH_TABLE_NB_SATELLITES, -1);
    cellEnd.assign(satellitesState.size() * RATIO_SIZE_HASH_TABLE_NB_SATELLITES, -1);

    satellitesStateBackup = satellitesState;
}

//------------------------------------------------------------------ PRIVE
Satellite Catalogue::handleLine(string line, int index)
{
    Satellite satellite;
    stringstream ss(line);
    string cellule;

    // metadata
    getline(ss, satellite.metadata.objectId, ',');
    getline(ss, satellite.metadata.objectName, ',');
    getline(ss, satellite.metadata.regime, ',');
    getline(ss, satellite.metadata.source, ',');

    // We don't use a_km
    getline(ss, cellule, ',');

    // state
    getline(ss, cellule, ',');
    satellite.state.x = stod(cellule);
    getline(ss, cellule, ',');
    satellite.state.y = stod(cellule);
    getline(ss, cellule, ',');
    satellite.state.z = stod(cellule);
    getline(ss, cellule, ',');
    satellite.state.vx = stod(cellule);
    getline(ss, cellule, ',');
    satellite.state.vy = stod(cellule);
    getline(ss, cellule, ',');
    satellite.state.vz = stod(cellule);

    satellite.state.id = index;

    return satellite;
}

//----------------------------------------------------- Méthodes protégées
