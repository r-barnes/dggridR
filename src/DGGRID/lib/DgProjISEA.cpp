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
// DgProjISEA.cpp: DgProjISEA class implementation
//
////////////////////////////////////////////////////////////////////////////////

#include <cfloat>
#include <cmath>
#include <climits>

#include <dglib/DgProjISEA.h>

using dgg::PRECISION;

////////////////////////////////////////////////////////////////////////////////
DgGeoCoord
DgProjISEAKernel::inverse (const DgProjTriCoord& addIn) const
{
   IcosaGridPt gridpt;
   gridpt.pt.x = addIn.coord().x();
   gridpt.pt.y = addIn.coord().y();
   gridpt.triangle = addIn.triNum();

   GeoCoord ll = snyderInv(gridpt, projTriRF_->sphIcosa().sphIcosa());
   return DgGeoCoord(ll.lon, ll.lat);

} // DgGeoCoord DgProjISEAKernel::inverse

////////////////////////////////////////////////////////////////////////////////
DgProjTriCoord
DgProjISEAKernel::forward (const DgGeoCoord& addIn) const
{
   GeoCoord ll;
   ll.lon = addIn.lon();
   ll.lat = addIn.lat();

   IcosaGridPt gridpt = snyderFwd(ll, projTriRF_->sphIcosa());
   return DgProjTriCoord(gridpt.triangle, DgDVec2D(gridpt.pt.x, gridpt.pt.y));

} // DgProjTriCoord DgProjISEAKernel::forward

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
/*
   The C++ methods above are wrappers for the C functions below, which were
   written by Lian Song and Kevin Sahr.
*/
////////////////////////////////////////////////////////////////////////////////

static const long double R1 = M_ISEA_R1;
static const long double R1S = R1 * R1;

static const long double DH    = M_ISEA_G;
static const long double GH    = 36.0L * M_PI_180;
static const long double cot30 = 1.0L / tanl(30.0L * M_PI_180);
static const long double tanDH = tanl(DH);
static const long double cosDH = cosl(DH);
static const long double sinGH = sinl(GH);
static const long double cosGH = cosl(GH);

static const long double originXOff = M_ISEA_ORIGIN_X_OFF;
static const long double originYOff = M_ISEA_ORIGIN_Y_OFF;
static const long double icosaEdge = 2.0L * originXOff;

////////////////////////////////////////////////////////////////////////////////
bool sllxyOnFace (const GeoCoord& geoVect, SphIcosa& sphico, int nTri,
                  Vec2D& Planevect)
/*
   ISEA projection: from sphere to plane, onto face nTri; returns false
   (Planevect unchanged) if the point lies outside that face
*/
{
   long double ph, fh, azh, azh1, dazh, h, dz, z, azh0, ag, cosAzh, sinAzh;
   const PreCompGeo& cent = sphico.triCen[nTri];

   long double cosLat = cosl(geoVect.lat);
   long double sinLat = sinl(geoVect.lat);

   dazh = sphico.dazh[nTri];

   // angular distance from the face center: atan2 of |c x v| and c . v is
   // well conditioned everywhere, unlike acos near the face center
   const long double dLon = geoVect.lon - cent.pt.lon;
   const long double cosDLon = cosl(dLon);
   const long double sinDLon = sinl(dLon);
   const long double cosZ = cent.sinLat * sinLat + cent.cosLat * cosLat * cosDLon;
   const long double cx = -cent.sinLat * cosLat * sinDLon;
   const long double cy = cent.sinLat * cosLat * cosDLon - cent.cosLat * sinLat;
   const long double cz = cent.cosLat * cosLat * sinDLon;
   z = atan2l(sqrtl(cx * cx + cy * cy + cz * cz), cosZ);

   if (z > DH + 0.00000005L)
      return false;

   azh = atan2l(cosLat * sinl(geoVect.lon - cent.pt.lon),
         cent.cosLat * sinLat - cent.sinLat * cosLat * cosl(geoVect.lon -
         cent.pt.lon)) - dazh;

   if (azh < 0.0L) azh = azh + M_2PI;
   azh0 = azh;
   // reduce to the sector [0, 120) deg; the intervals must match the ones used
   // below to rotate back ([120, 240) and [240, 360))
   if ((azh >= 120.0L * M_PI_180) && (azh < 240.0L * M_PI_180)) azh -= 120.0L * M_PI_180;
   if (azh >= 240.0L * M_PI_180) azh -= 240.0L * M_PI_180;

   cosAzh = cosl(azh);
   sinAzh = sinl(azh);

   dz = atan2l(tanDH, cosAzh + cot30 * sinAzh);

   if (z > dz + 0.00000005L)
      return false;

   h = acosl(sinAzh * sinGH * cosDH - cosAzh * cosGH);
   ag = azh + GH + h - 180.0L * M_PI_180;
   azh1 = atan2l(2.0L * ag, R1S * tanDH * tanDH - 2.0L * ag * cot30);
   fh = tanDH / (2.0L * (cosl(azh1) + cot30 * sinl(azh1)) * sinl(dz / 2.0L));
   ph = 2.0L * R1 * fh * sinl(z / 2.0L);

   if ((azh0 >= 120.0L * M_PI_180) && (azh0 < 240.0L * M_PI_180)) azh1 += 120.0L * M_PI_180;
   if (azh0 >= 240.0L * M_PI_180) azh1 += 240L * M_PI_180;

   Planevect.x = (ph * sinl(azh1) + originXOff) / icosaEdge;
   Planevect.y = (ph * cosl(azh1) + originYOff) / icosaEdge;

   return true;

} /* bool sllxyOnFace */

////////////////////////////////////////////////////////////////////////////////
Vec2D sllxy (const GeoCoord& geoVect, SphIcosa& sphico, int nTri)
/*
   ISEA projection: from sphere to plane; Fatal if the point is not on face
   nTri
*/
{
   Vec2D Planevect;
   if (!sllxyOnFace(geoVect, sphico, nTri, Planevect)) {
      dgcout << "nTri: " << nTri << "  The point: ";
      printGeoCoord(geoVect);
      dgcout << " is located on another polygon." << std::endl;
      report("Unable to continue.", DgBase::Fatal);
   }

   return Planevect;

} /* Vec2D sllxy */

////////////////////////////////////////////////////////////////////////////////
IcosaGridPt snyderFwd (const GeoCoord& ll, DgSphIcosa& sphicosa)
/*
   project the point ll (lat, lon in radius) to the
   plane and return relevant info in IcosaGridPt
*/
{
   IcosaGridPt gridpt;

   gridpt.triangle = sphicosa.whichIcosaTri(ll);
   gridpt.pt = sllxy(ll, sphicosa.sphIcosa(), gridpt.triangle);

   return gridpt;

} /* IcosaGridPt snyderFwd */

////////////////////////////////////////////////////////////////////////////////
GeoCoord snyderInv (const IcosaGridPt& icosaPt, SphIcosa& sphicosa)
/*
    project the point icosaPt.pt (x, y in ISEA in the coordinate
    system of the specified triangle) to lon, lat in radians

    this replaces the old snyderInv/sxyll combo.
*/
{
  long double ddazh,ph,fh,azh,azh1,dazh,h,fazh,flazh,dz,z;
  long double azh0;
  GeoCoord Geovect;
  const PreCompGeo& cent = sphicosa.triCen[icosaPt.triangle];

  Vec2D pt;
  pt.x = icosaPt.pt.x * icosaEdge - originXOff;
  pt.y = icosaPt.pt.y * icosaEdge - originYOff;

  ddazh = sphicosa.dazh[icosaPt.triangle];

  if ((fabsl(pt.x) < PRECISION) && (fabsl(pt.y) < PRECISION))
  {
    Geovect.lat=cent.pt.lat; Geovect.lon=cent.pt.lon;
  }
  else
  {
    ph=sqrtl(pt.x*pt.x+pt.y*pt.y);
    azh1=atan2l(pt.x,pt.y);

    if (azh1<0.0L) azh1=azh1+M_2PI;
    azh0=azh1;
    // reduce to the sector [0, 120) deg; the intervals must match the ones
    // used below to rotate back ([120, 240) and [240, 360))
    if ((azh1>=120.0L*M_PI_180) && (azh1<240.0L*M_PI_180)) azh1=azh1-120.0L*M_PI_180;
    if (azh1>=240.0L*M_PI_180) azh1=azh1-240.0L*M_PI_180;

    azh=azh1;

    if (fabsl(azh1) > PRECISION)
    {
       long double agh=R1S*tanDH*tanDH/(2.0L*(1.0L/tanl(azh1)+cot30));

       //cout << "agh: " << agh << std::endl;

       dazh=1.0L;
       const int maxIter = 50;
       int nIter = 0;
       while (fabsl(dazh) > PRECISION)
        {
         if (++nIter > maxIter)
            report("snyderInv(): azimuth iteration did not converge for point (" +
                   dgg::util::to_string(pt.x) + ", " + dgg::util::to_string(pt.y) +
                   ") on triangle " + dgg::util::to_string(icosaPt.triangle),
                   DgBase::Fatal);
         h=acosl(sinl(azh)*sinGH*cosDH-cosl(azh)*cosGH);
         fazh=agh-azh-GH-h+M_PI_L;
         flazh=((cosl(azh)*sinGH*cosDH+sinl(azh)*cosGH)/sinl(h))-1.0L;
         dazh=-fazh/flazh;
         azh=azh+dazh;
         //cout << "loop: h: " << h << "  fazh: " << fazh*M_180_PI <<
         //  "  flazh: " << flazh*M_180_PI <<
         //  "  dazh: " << dazh*M_180_PI <<
         //  "  azh: " << azh*M_180_PI << std::endl;
        }
    }
    else azh = azh1 = 0.0L;

    dz=atan2l(tanDH,cosl(azh)+cot30*sinl(azh));
    fh=tanDH/(2.0L*(cosl(azh1)+cot30*sinl(azh1))*sinl(dz/2.0L));
    // ph/(2 R1 fh) exceeds 1 only by rounding for points on the face; a
    // larger excess means the point is outside the face
    long double sinHalfZ = ph/(2.0L*R1*fh);
    if (sinHalfZ > M_ONE) {
       if (sinHalfZ > M_ONE + 1.0e-12L)
          report("snyderInv(): point (" + dgg::util::to_string(pt.x) + ", " +
                 dgg::util::to_string(pt.y) + ") is outside triangle " +
                 dgg::util::to_string(icosaPt.triangle), DgBase::Fatal);
       sinHalfZ = M_ONE;
    }
    z=2.0L*asinl(sinHalfZ);
    if ((azh0>=120.0L*M_PI_180) && (azh0<240.0L*M_PI_180)) azh=azh+120.0L*M_PI_180;
    if (azh0>=240.0L*M_PI_180) azh=azh+240.0L*M_PI_180;

    // now reposition to the actual triangle

    azh += ddazh;

    while (azh <= -M_PI_L) azh += M_2PI;
    while (azh > M_PI_L) azh -= M_2PI;

    // rotate from the face center by (z, azh) in 3D; unlike asin of the
    // sine of the latitude this stays well conditioned at the poles
    Geovect = GCdaz(cent.pt, z, azh);
    if (Geovect.lon <= -M_PI_L) Geovect.lon += M_2PI;
    if (Geovect.lon >= M_PI_L) Geovect.lon -= M_2PI;
  }
  return Geovect;

} /* GeoCoord snyderInv */

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
