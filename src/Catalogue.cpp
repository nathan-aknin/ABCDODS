/*************************************************************************
                           Catalogue  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Réalisation de la classe <Catalogue> (fichier Catalogue.cpp) ------------

//---------------------------------------------------------------- INCLUDE

//-------------------------------------------------------- Include système
using namespace std;
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

//------------------------------------------------------ Include personnel
#include "Catalogue.h"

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

//-------------------------------------------- Constructeurs - destructeur
Catalogue::Catalogue(string csvFile)
{
    ifstream file(csvFile);
    if (!file.is_open())
    {
        cerr << "ERROR : FILE " << csvFile << "NOT OPEN" << endl;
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
        sat = handleLine(line,index);
        satellitesMeta.push_back(sat.metadata);
        satellitesState.push_back(sat.state);
        ++index;
    }
}

//------------------------------------------------------------------ PRIVE
Satellite Catalogue::handleLine(string line, int index)
{
    Satellite satellite;
    stringstream ss(line);
    string cellule;

    //metadata
    getline(ss, satellite.metadata.objectId, ',');
    getline(ss, satellite.metadata.objectName, ',');
    getline(ss, satellite.metadata.regime, ',');
    getline(ss, satellite.metadata.source, ',');
    
    //We don't use a_km
    getline(ss, cellule, ',');
    
    //state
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
