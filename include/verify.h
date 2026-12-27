/****************************************************************************************
 * File:        verify.h
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Verification de l'ensemble des objets en collision entre variantes.
 ****************************************************************************************/

#ifndef VERIFY_H
#define VERIFY_H

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

#include "broadphase.h"

static bool sameCollidedSet(const std::vector<SatelliteState> &a,
                            const std::vector<SatelliteState> &b,
                            std::vector<uint32_t> *diffOut)
{
    auto ids = [](const std::vector<SatelliteState> &s)
    {
        std::vector<uint32_t> v;
        for (const SatelliteState &st : s)
            if (st.collided)
                v.push_back(st.id);
        std::sort(v.begin(), v.end());
        return v;
    };
    std::vector<uint32_t> ia = ids(a);
    std::vector<uint32_t> ib = ids(b);
    if (diffOut)
    {
        diffOut->clear();
        std::set_symmetric_difference(ia.begin(), ia.end(), ib.begin(), ib.end(),
                                      std::back_inserter(*diffOut));
    }
    return ia == ib;
}

static int countCollided(const std::vector<SatelliteState> &states)
{
    int n = 0;
    for (const SatelliteState &s : states)
        if (s.collided)
            ++n;
    return n;
}

#endif
