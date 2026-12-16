/*************************************************************************
                           Satellite  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Interface de la classe <Satellite> (fichier Satellite.h) ----------------
#if !defined(SATELLITE_H)
#define SATELLITE_H

using namespace std;
#include <iostream>
#include <array>

//--------------------------------------------------- Interfaces utilisées

//------------------------------------------------------------- Constantes

//------------------------------------------------------------------ Types

//------------------------------------------------------------------------
// Rôle de la classe <Satellite>
//
//
//------------------------------------------------------------------------

class Satellite
{
    //----------------------------------------------------------------- PUBLIC

public:
    //----------------------------------------------------- Méthodes publiques
    void updatePosition(float elapsedTime);
    bool collidesWith(array<float, 3> posOtherSatellite, float trigger);

    array<float, 3> getPosition();
    array<float, 3> getSpeed();

    //------------------------------------------------- Surcharge d'opérateurs
    Satellite &operator=(const Satellite &unSatellite);
    // Mode d'emploi :
    //
    // Contrat :
    //

    //-------------------------------------------- Constructeurs - destructeur
    Satellite(const Satellite &unSatellite);
    // Mode d'emploi (constructeur de copie) :
    //
    // Contrat :
    //

    Satellite(string objectId,
              string objectName,
              float posX, float posY, float posZ,
              float vX, float vY, float vZ,
              float aKm,
              string source,
              string regime);

    virtual ~Satellite();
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
    array<float, 3> pos;
    array<float, 3> speed;
    float aKm;
    string source;
    string regime;
};

//-------------------------------- Autres définitions dépendantes de <Satellite>

#endif // SATELLITE_H
