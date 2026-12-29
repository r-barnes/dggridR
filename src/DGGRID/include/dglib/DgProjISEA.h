/*******************************************************************************
    Copyright (C) 2023 Kevin Sahr

    This file is part of DGGRID.

    DGGRID is free software: you can redistribute it and/or modify
    it under the terms of the GNU Affero General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    DGGRID is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Affero General Public License for more details.

    You should have received a copy of the GNU Affero General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*******************************************************************************/
////////////////////////////////////////////////////////////////////////////////
//
// DgProjISEA.h: DgProjISEA class definitions
//
////////////////////////////////////////////////////////////////////////////////

#ifndef DGPROJ_ISEA_H
#define DGPROJ_ISEA_H

#include <dglib/Dg2WayConverter.h>
#include <dglib/DgContCartRF.h>
#include <dglib/DgConverter.h>
#include <dglib/DgDVec2D.h>
#include <dglib/DgEllipsoidRF.h>
#include <dglib/DgGeoSphRF.h>
#include <dglib/DgIcosaProj.h>
#include <dglib/DgIVec2D.h>
#include <dglib/DgLocation.h>
#include <dglib/DgPolygon.h>
#include <dglib/DgProjTriRF.h>
#include <dglib/DgRF.h>
#include <dglib/DgUtil.h>

#include <climits>
#include <iostream>

////////////////////////////////////////////////////////////////////////////////
struct DgProjISEAKernel {

   explicit DgProjISEAKernel (const DgProjTriRF& projTriRF)
      : projTriRF_(&projTriRF) {}

   DgProjTriCoord forward (const DgGeoCoord& addIn) const;
   DgGeoCoord     inverse (const DgProjTriCoord& addIn) const;

   const DgProjTriRF* projTriRF_;
};

using DgProjISEAFwd = DgIcosaProjConverter<DgProjISEAKernel, true>;
using DgProjISEAInv = DgIcosaProjConverter<DgProjISEAKernel, false>;

////////////////////////////////////////////////////////////////////////////////
class DgProjISEA : public DgIcosaProj {

   public:

      DgProjISEA (const DgRF<DgGeoCoord, long double>& geoRF,
                    const DgRF<DgProjTriCoord, long double>& projTriRF)
         : DgIcosaProj(*(new DgProjISEAFwd(geoRF, projTriRF)),
                       *(new DgProjISEAInv(projTriRF, geoRF))) {}
};

/* C projection functions */

// project onto face tri; Fatal if the point is not on that face
Vec2D sllxy (const GeoCoord& Geovect, SphIcosa& sphico,
             int tri);

// project onto face tri; returns false if the point is not on that face
bool sllxyOnFace (const GeoCoord& Geovect, SphIcosa& sphico, int tri,
                  Vec2D& out);

IcosaGridPt snyderFwd (const GeoCoord& ll, DgSphIcosa& sphicosa);

GeoCoord snyderInv (const IcosaGridPt& pt, SphIcosa& sphicosa);

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
#endif
