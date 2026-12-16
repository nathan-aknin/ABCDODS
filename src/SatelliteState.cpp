/*************************************************************************
                           SatelliteState  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Réalisation de la classe <SatelliteState> (fichier SatelliteState.cpp) ------------

//---------------------------------------------------------------- INCLUDE

//-------------------------------------------------------- Include système
using namespace std;
#include <iostream>
#include <cmath>

//------------------------------------------------------ Include personnel
#include "SatelliteState.h"

//------------------------------------------------------------- Constantes

//----------------------------------------------------------------- PUBLIC

//----------------------------------------------------- Méthodes publiques
void SatelliteState::setPosition(array<float, 3> newPos)
{
    pos = newPos;
}

array<float, 3> SatelliteState::getPosition()
{
    return pos;
}

array<float, 3> SatelliteState::getSpeed()
{
    return speed;
}

//------------------------------------------------- Surcharge d'opérateurs
ostream &operator<<(ostream &os, const SatelliteState &aSatelliteState)
{
    os << "pos=(" << aSatelliteState.pos[0] << ", " << aSatelliteState.pos[1] << ", " << aSatelliteState.pos[2] << ")"
       << " speed=(" << aSatelliteState.speed[0] << ", " << aSatelliteState.speed[1] << ", " << aSatelliteState.speed[2] << ")";
    return os;
}

//-------------------------------------------- Constructeurs - destructeur
SatelliteState::SatelliteState(
    float posX, float posY, float posZ,
    float vX, float vY, float vZ)
    : pos{posX, posY, posZ},
      speed{vX, vY, vZ}{
}

//------------------------------------------------------------------ PRIVE

//----------------------------------------------------- Méthodes protégées
