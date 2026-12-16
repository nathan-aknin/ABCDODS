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
void SatelliteState::updatePosition(float elapsedTime)
{
    this->pos[0] += this->speed[0] * elapsedTime;
    this->pos[1] += this->speed[1] * elapsedTime;
    this->pos[2] += this->speed[2] * elapsedTime;
}

bool SatelliteState::collidesWith(array<float, 3> posOtherSatelliteState, float trigger)
{
    float dX = this->pos[0] - posOtherSatelliteState[0];
    float dY = this->pos[1] - posOtherSatelliteState[1];
    float dZ = this->pos[2] - posOtherSatelliteState[2];

    return sqrt(dX * dX + dY * dY + dZ * dZ) <= trigger;
}

void SatelliteState::setPosition(array<float, 3> pos)
{
    this->pos.at(0) = pos.at(0);
    this->pos.at(1) = pos.at(1);
    this->pos.at(2) = pos.at(2);
}

array<float, 3> SatelliteState::getPosition()
{
    return this->pos;
}

array<float, 3> SatelliteState::getSpeed()
{
    return this->speed;
}

//------------------------------------------------- Surcharge d'opérateurs
ostream &operator<<(ostream &os, const SatelliteState &unSatelliteState)
{
    os << "pos=(" << unSatelliteState.pos[0] << ", " << unSatelliteState.pos[1] << ", " << unSatelliteState.pos[2] << ")"
       << " speed=(" << unSatelliteState.speed[0] << ", " << unSatelliteState.speed[1] << ", " << unSatelliteState.speed[2] << ")"
       << " aKm=" << unSatelliteState.aKm;
    return os;
}

//-------------------------------------------- Constructeurs - destructeur
SatelliteState::SatelliteState(
    float posX, float posY, float posZ,
    float vX, float vY, float vZ,
    float aKm )
    : pos{posX, posY, posZ},
      speed{vX, vY, vZ},
      aKm(aKm)
{
}

//------------------------------------------------------------------ PRIVE

//----------------------------------------------------- Méthodes protégées
