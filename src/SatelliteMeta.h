/*************************************************************************
                           SatelliteMeta  -  description
                             -------------------
    Rôle : ensemble des labels d'un objet, côté CPU seulement.
           
*************************************************************************/

#include <string>

#if !defined(SATELLITEMETA_H)
#define SATELLITEMETA_H

struct SatelliteMeta
{
    std::string objectId;
    std::string objectName;
    std::string source; 
    std::string regime;
};

#endif // SatelliteMeta_H
