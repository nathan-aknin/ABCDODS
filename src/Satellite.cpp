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

//------------------------------------------------------ Include personnel
#include "Satellite.h"

//------------------------------------------------------------- Constantes

//----------------------------------------------------------------- PUBLIC

//----------------------------------------------------- Méthodes publiques
void Satellite::updateSatellite(float elapsedTime)
{
    pos[0] += speed[0] * elapsedTime;
    pos[1] += speed[1] * elapsedTime;
    pos[2] += speed[2] * elapsedTime;
}

array<float, 3> Satellite::getPosition()
{
    return pos;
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
