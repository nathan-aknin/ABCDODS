/*************************************************************************
                           Satellite  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Réalisation de la classe <Satellite> (fichier Satellite.cpp) ------------

//---------------------------------------------------------------- INCLUDE

//-------------------------------------------------------- Include système
using namespace std;
#include <iostream>
#include <cmath>

//------------------------------------------------------ Include personnel
#include "Satellite.h"

//------------------------------------------------------------- Constantes

//----------------------------------------------------------------- PUBLIC

//----------------------------------------------------- Méthodes publiques
void Satellite::updatePosition(float elapsedTime)
{
    pos[0] += speed[0] * elapsedTime;
    pos[1] += speed[1] * elapsedTime;
    pos[2] += speed[2] * elapsedTime;
}

bool Satellite::collidesWith(array<float, 3> posOtherSatellite, float trigger){
    float dX = pos[0] - posOtherSatellite[0];
    float dY = pos[1] - posOtherSatellite[1];
    float dZ = pos[2] - posOtherSatellite[2];

    return sqrt(dX*dX + dY*dY + dZ*dZ) <= trigger;
}

array<float, 3> Satellite::getPosition()
{
    return pos;
}

array<float, 3> Satellite::getSpeed()
{
    return speed;
}

//------------------------------------------------- Surcharge d'opérateurs

//-------------------------------------------- Constructeurs - destructeur
Satellite::Satellite(string objectId,
                     string objectName,
                     float posX, float posY, float posZ,
                     float vX, float vY, float vZ,
                     float aKm,
                     string source,
                     string regime)
    : objectId(objectId),
      objectName(objectName),
      pos{posX, posY, posZ},
      speed{vX, vY, vZ},
      aKm(aKm),
      source(source),
      regime(regime)
{
}

//------------------------------------------------------------------ PRIVE

//----------------------------------------------------- Méthodes protégées
