/*************************************************************************
                           SatelliteMeta  -  description
                             -------------------
    début                : $DATE$
    copyright            : (C) $YEAR$ par $AUTHOR$
    e-mail               : $EMAIL$
*************************************************************************/

//---------- Réalisation de la classe <SatelliteMeta> (fichier SatelliteMeta.cpp) ------------

//---------------------------------------------------------------- INCLUDE

//-------------------------------------------------------- Include système
using namespace std;
#include <iostream>
#include <cmath>

//------------------------------------------------------ Include personnel
#include "SatelliteMeta.h"

//------------------------------------------------------------- Constantes

//----------------------------------------------------------------- PUBLIC

//----------------------------------------------------- Méthodes publiques

//------------------------------------------------- Surcharge d'opérateurs
ostream &operator<<(ostream &os, const SatelliteMeta &unSatelliteMeta)
{
    os << "objectId=" << unSatelliteMeta.objectId
       << " objectName=" << unSatelliteMeta.objectName
       << " source=" << unSatelliteMeta.source
       << " regime=" << unSatelliteMeta.regime;
    return os;
}

//-------------------------------------------- Constructeurs - destructeur
SatelliteMeta::SatelliteMeta(string objectId,
                             string objectName,
                             string source,
                             string regime)
    : objectId(objectId),
      objectName(objectName),
      source(source),
      regime(regime)
{
}

//------------------------------------------------------------------ PRIVE

//----------------------------------------------------- Méthodes protégées
