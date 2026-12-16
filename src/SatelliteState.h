/*************************************************************************
                           SatelliteState  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Interface de la classe <SatelliteState> (fichier SatelliteState.h) ----------------
#if !defined(SATELLITESTATE_H)
#define SATELLITESTATE_H

using namespace std;
#include <array>
#include <iostream>

//--------------------------------------------------- Interfaces utilisées

//------------------------------------------------------------- Constantes

//------------------------------------------------------------------ Types

//------------------------------------------------------------------------
// Rôle de la classe <SatelliteState>
//
//
//------------------------------------------------------------------------

class SatelliteState
{
    //----------------------------------------------------------------- PUBLIC

public:
    //----------------------------------------------------- Méthodes publiques
    void updatePosition(float elapsedTime);
    bool collidesWith(array<float, 3> posOtherSatelliteState, float trigger);
    void setPosition(array<float, 3> pos);
    array<float, 3> getPosition();
    array<float, 3> getSpeed();

    //------------------------------------------------- Surcharge d'opérateurs
    SatelliteState &operator=(const SatelliteState &unSatelliteState);
    // Mode d'emploi :
    //
    // Contrat :
    //

    friend ostream &operator<<(ostream &os, const SatelliteState &unSatelliteState);


    //-------------------------------------------- Constructeurs - destructeur
    SatelliteState(const SatelliteState &unSatelliteState);
    // Mode d'emploi (constructeur de copie) :
    //
    // Contrat :
    //

    SatelliteState(float posX, float posY, float posZ, float vX, float vY, float vZ, float aKm);

    virtual ~SatelliteState();
    // Mode d'emploi :
    //
    // Contrat :
    //

    //------------------------------------------------------------------ PRIVE

protected:
    //----------------------------------------------------- Méthodes protégées

    //----------------------------------------------------- Attributs protégés
    array<float, 3> pos;
    array<float, 3> speed;
    float aKm;
};

//-------------------------------- Autres définitions dépendantes de <SatelliteState>

#endif // SatelliteState_H
