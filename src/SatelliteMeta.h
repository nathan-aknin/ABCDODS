/*************************************************************************
                           SatelliteMeta  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Interface de la classe <SatelliteMeta> (fichier SatelliteMeta.h) ----------------
#if !defined(SATELLITEMETA_H)
#define SATELLITEMETA_H

using namespace std;
#include <iostream>

//--------------------------------------------------- Interfaces utilisées

//------------------------------------------------------------- Constantes

//------------------------------------------------------------------ Types

//------------------------------------------------------------------------
// Rôle de la classe <SatelliteMeta>
//
//
//------------------------------------------------------------------------

class SatelliteMeta
{
    //----------------------------------------------------------------- PUBLIC

public:
    //----------------------------------------------------- Méthodes publiques
    string getObjectId() { return objectId; };
    string getObjectName() { return objectName; };
    string getSource() { return source; };
    string getRegime() { return regime; };

    //------------------------------------------------- Surcharge d'opérateurs
    SatelliteMeta &operator=(const SatelliteMeta &unSatelliteMeta);
    // Mode d'emploi :
    //
    // Contrat :
    //

    friend ostream &operator<<(ostream &os, const SatelliteMeta &unSatelliteMeta);

    //-------------------------------------------- Constructeurs - destructeur
    SatelliteMeta(const SatelliteMeta &unSatelliteMeta);
    // Mode d'emploi (constructeur de copie) :
    //
    // Contrat :
    //

    SatelliteMeta(string objectId,
                  string objectName,
                  string source,
                  string regime);

    virtual ~SatelliteMeta();
    // Mode d'emploi :
    //
    // Contrat :
    //

    //------------------------------------------------------------------ PRIVE

protected:
    //----------------------------------------------------- Méthodes protégées

    //----------------------------------------------------- Attributs protégés
    string objectId;
    string objectName;
    string source;
    string regime;
};

//-------------------------------- Autres définitions dépendantes de <SatelliteMeta>

#endif // SatelliteMeta_H
