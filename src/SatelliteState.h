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
    void setPosition(array<float, 3> pos);
    array<float, 3> getPosition();
    array<float, 3> getSpeed();

    //------------------------------------------------- Surcharge d'opérateurs
    friend ostream &operator<<(ostream &os, const SatelliteState &unSatelliteState);


    //-------------------------------------------- Constructeurs - destructeur
    SatelliteState(float posX, float posY, float posZ, float vX, float vY, float vZ);
    //------------------------------------------------------------------ PRIVE

protected:
    //----------------------------------------------------- Méthodes protégées

    //----------------------------------------------------- Attributs protégés
    array<float, 3> pos;
    array<float, 3> speed;
};

//-------------------------------- Autres définitions dépendantes de <SatelliteState>

#endif // SatelliteState_H
