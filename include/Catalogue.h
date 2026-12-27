/****************************************************************************************
 * File:        Catalogue.h
 * Author:      elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Interface de la classe Catalogue.
 ****************************************************************************************/

//---------- Interface de la classe <Catalogue> (fichier Catalogue.h) ----------------
#if ! defined ( CATALOGUE_H )
#define CATALOGUE_H

using namespace std;

//--------------------------------------------------- Interfaces utilisées
#include "Satellite.h"
#include <vector>

//------------------------------------------------------------- Constantes

//------------------------------------------------------------------ Types

//------------------------------------------------------------------------
// Rôle de la classe <Catalogue>
//
//
//------------------------------------------------------------------------

class Catalogue {
//----------------------------------------------------------------- PUBLIC

public:
//----------------------------------------------------- Méthodes publiques
    vector<SatelliteMeta>& getSatellitesMeta();
    vector<SatelliteState>& getSatellitesState();
    vector<int>& getVectorCellStart();
    vector<int>& getVectorCellEnd();
    int getCellStart(uint32_t hash);
    int getCellEnd(uint32_t hash);
    void initialiseHashTable();
    void resetCatalogue();
    void saveSatellites();
    vector<SatelliteState>& getSatellitesStateBackup();

//-------------------------------------------- Constructeurs - destructeur
    Catalogue (string csvFile);
    // Mode d'emploi :
    //
    // Contrat :
    //

//------------------------------------------------------------------ PRIVE
Satellite handleLine(string line,int index);


protected:
//----------------------------------------------------- Méthodes protégées

//----------------------------------------------------- Attributs protégés
    vector<SatelliteMeta> satellitesMeta;
    vector<SatelliteState> satellitesState;
    vector<SatelliteState> satellitesStateBackup;
    vector<int> cellStart; //Pour chaque valeur de hash dit l'index de début pour les satellites trié   
    vector<int> cellEnd; //Pour chaque valeur de hash dit l'index de fin pour les satellites trié   
};

//-------------------------------- Autres définitions dépendantes de <Catalogue>

#endif // CATALOGUE_H

