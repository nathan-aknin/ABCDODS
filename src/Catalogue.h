/*************************************************************************
                           Catalogue  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Interface de la classe <Catalogue> (fichier Catalogue.h) ----------------
#if ! defined ( CATALOGUE_H )
#define CATALOGUE_H

using namespace std;

//--------------------------------------------------- Interfaces utilisées
#include "Satellite.h"
#include <vector>
#include <list>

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
    list<uint32_t> hashTable; //Pour chaque valeur de hash dit l'index de début pour les satellites trié (il suffit de regarder le hash suivant pour savoir la fin)       
};

//-------------------------------- Autres définitions dépendantes de <Catalogue>

#endif // CATALOGUE_H

