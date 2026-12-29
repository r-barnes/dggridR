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
// DgIDGGBase.cpp: DgIDGGBase class implementation
//
// Version 7.0 - Kevin Sahr, 11/15/14
// Version 6.1 - Kevin Sahr, 5/23/13
//
////////////////////////////////////////////////////////////////////////////////

#include <cfloat>
#include <climits>
#include <cmath>
#include <string.h>

#include <dglib/DgBoundedIDGG.h>
#include <dglib/DgDVec3D.h>
#include <dglib/DgCell.h>
#include <dglib/DgDmdD4Grid2DS.h>
#include <dglib/DgHexGrid2DS.h>
#include <dglib/DgIDGGBase.h>
#include <dglib/DgIDGGSBase.h>
#include <dglib/DgHexIDGGS.h>
#include <dglib/DgProjFuller.h>
#include <dglib/DgProjISEA.h>
#include <dglib/DgProjIVEA.h>
#include <dglib/DgProjIcosaGnomonic.h>
#include <dglib/DgRadixString.h>
#include <dglib/DgSeqNumRF.h>
#include <dglib/DgSeriesConverter.h>
#include <dglib/DgTriGrid2DS.h>
#include <dglib/DgHierNdxSystemRFSBase.h>
#include <algorithm>
#include <vector>

namespace {

////////////////////////////////////////////////////////////////////////////////
// Drop the points of the boundary vec (in a geographic frame) that are within
// dupTol radians of the previous point kept, including a last point that
// repeats the first: duplicates add nothing to a ring, and some formats and
// tools treat them as degenerate edges.
void
dropDuplicatePoints (DgPolygon& vec)
{
   const long double dupTol = 1.0e-12L;

   std::vector<DgAddressBase*>& v = vec.addressVec();
   if (v.size() < 2) return;

   auto vecOf = [&](const DgAddressBase* a) {
      const DgGeoCoord& g = dynamic_cast<const DgAddress<DgGeoCoord>&>(*a).address();
      return DgDVec3D::fromLatLon(g.lat(), g.lon());
   };

   std::vector<DgAddressBase*> kept;
   kept.push_back(v[0]);
   DgDVec3D last = vecOf(v[0]);
   for (unsigned long i = 1; i < v.size(); i++)
   {
      const DgDVec3D p = vecOf(v[i]);
      if (DgDVec3D::angleBetween(p, last) < dupTol)
         delete v[i];
      else
      {
         kept.push_back(v[i]);
         last = p;
      }
   }

   while (kept.size() > 1 &&
          DgDVec3D::angleBetween(vecOf(kept.back()), vecOf(kept[0])) < dupTol)
   {
      delete kept.back();
      kept.pop_back();
   }

   v = kept;

} // void dropDuplicatePoints

} // anonymous namespace

////////////////////////////////////////////////////////////////////////////////
const DgGeoSphRF&  DgIDGGBase::geoRF      (void) const { return dggs()->geoRF(); }
const DgGeoCoord&  DgIDGGBase::vert0      (void) const { return dggs()->vert0(); }
long double        DgIDGGBase::azDegs     (void) const { return dggs()->azDegs(); }
const std::string& DgIDGGBase::projType   (void) const { return dggs()->projType(); }
DgGridTopology     DgIDGGBase::gridTopo   (void) const { return dggs()->gridTopo(); }
DgGridMetric       DgIDGGBase::gridMetric (void) const { return dggs()->gridMetric(); }

////////////////////////////////////////////////////////////////////////////////
const DgQuadEdgeCells DgIDGGBase::edgeTable_[12] = {

   DgQuadEdgeCells(0,  true,  0,  0, 0, 0, 0), // quad 0 should never occur
   DgQuadEdgeCells(1,  true,  0,  2, 10, 6, 5),
   DgQuadEdgeCells(2,  true,  0,  3, 6, 7, 1),
   DgQuadEdgeCells(3,  true,  0,  4, 7, 8, 2),
   DgQuadEdgeCells(4,  true,  0,  5, 8, 9, 3),
   DgQuadEdgeCells(5,  true,  0,  1, 9, 10, 4),
   DgQuadEdgeCells(6,  false, 11, 2, 10, 7, 1),
   DgQuadEdgeCells(7,  false, 11, 3, 6, 8, 2),
   DgQuadEdgeCells(8,  false, 11, 4, 7, 9, 3),
   DgQuadEdgeCells(9,  false, 11, 5, 8, 10, 4),
   DgQuadEdgeCells(10, false, 11, 1, 9, 6, 5),
   DgQuadEdgeCells(11, false, 11, 0, 0, 0, 0)  // quad 11 should never occur

};

////////////////////////////////////////////////////////////////////////////////
const char*
DgIDGGBase::str2add (DgQ2DICoord* add, const char* str, char delimiter) const
{
   if (!str || !*str) {
      ::report("DgQ2DIRF::fromString() invalid input ", DgBase::Fatal);
      return nullptr;
   }

   dgg::util::Tokenizer tok(str, delimiter);

   // get the quadNum
   int q = -1;
   if (!tok.nextInt(q)) {
      ::report("DgQ2DIRF::fromString() invalid value in string " +
               tok.lastTokenForMsg(), DgBase::Fatal);
      return nullptr;
   }

   const char* tmp = tok.restSkipDelims();
   if (!*tmp) {
      ::report("DgQ2DIRF::fromString() invalid input ", DgBase::Fatal);
      return nullptr;
   }

   DgIVec2D vec;
   tmp = vec.fromString(tmp, delimiter);

   if (add) *add = DgQ2DICoord(q, vec);

   return tmp;

} // const char* DgIDGGBase::str2add

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
DgIDGGBase::DgIDGGBase (const DgIDGGSBase* dggs, const DgGeoSphRF& geoRF,
             unsigned int aperture, int res, const std::string& name,
             DgGridTopology gridTopo, DgGridMetric gridMetric,
             unsigned int precision)
   : DgDiscTopoRF<DgQ2DICoord, DgGeoCoord, long double>
          (geoRF.network(), geoRF, name, gridTopo, gridMetric),
     dggs_ (dggs), sphIcosa_(0), aperture_(aperture), res_(res),
     allocRes_(res), isClassI_(true), isClassIII_(false),
     isAligned_(false), isCongruent_(false), mag_(0), maxD_(0),
     radix_(0), maxI_(0), maxJ_(0),
     precision_(precision), grid2D_(0), grid2DS_(0), ccFrame_(0),
     projTriRF_(0), vertexRF_(0), q2ddRF_(0), bndRF_(0), planeRF_(0), seqNumRF_(0)
{
   //initialize();

} // DgIDGGBase::DgIDGGBase

////////////////////////////////////////////////////////////////////////////////
/*
DgIDGGBase::DgIDGGBase (const DgIDGGBase& rfIn)
   : DgDiscRF<DgQ2DICoord, DgGeoCoord, long double> (rfIn),
        dggs_ (NULL), sphIcosa_(0), aperture_(rfIn.aperture()),
        res_(rfIn.res()), precision_(rfIn.precision()),
        grid2D_(0), grid2DS_(0), ccFrame_(0), projTriRF_(0),
        vertexRF_(0), q2ddRF_(0), bndRF_(0), planeRF_(0),
        zorderRF_ (0), zorderStrRF_ (0), z3RF_ (0), z3StrRF_ (0), z7RF_ (0), z7StrRF_ (0)
{
   //initialize();

} // DgIDGGBase::DgIDGGBase
*/

////////////////////////////////////////////////////////////////////////////////
DgIDGGBase::~DgIDGGBase()
{
 delete sphIcosa_;
 delete bndRF_;
}

////////////////////////////////////////////////////////////////////////////////
void
DgIDGGBase::createConverters (void)
{
   grid2D_ = dynamic_cast<const DgDiscRF2D*>(grid2DS().grids()[res()]);
   //cout << "== GRID2D: " << std::string(*grid2D_);

   bndRF_ = new DgBoundedIDGG(*this);
   //cout << "== BNDRF:: " << std::string(*bndRF_) << std::endl;

   // the sequence number frame is backed by the DGG and needs bndRF_
   seqNumRF_ = DgSeqNumRF::makeRF(*this, name() + std::string("seqNum"));

   // create the intermediate RFs

   projTriRF_ = DgProjTriRF::makeRF(network(), name() + std::string("projTri"),
                sphIcosa_);
   vertexRF_ = DgVertex2DDRF::makeRF(network(), name() + std::string("vertex"));
   q2ddRF_ = DgQ2DDRF::makeRF(network(), name() + std::string("q2dd"));
   planeRF_ = DgPlaneTriRF::makeRF(network(), name() + std::string("plane"));

   // create the converters; for convenience use where they are in overall
   // sequence for name

   DgIcosaProj* icosaProj = NULL;
   if (projType() == "ISEA")
      icosaProj = new DgProjISEA(geoRF(), projTriRF());
   else if (projType() == "IVEA")
      icosaProj = new DgProjIVEA(geoRF(), projTriRF());
   else if (projType() == "GNOMONIC")
      icosaProj = new DgProjIcosaGnomonic(geoRF(), projTriRF());
   else if (projType() == "FULLER")
      icosaProj = new DgProjFuller(geoRF(), projTriRF());
   else
      report("DgIDGGBase::initialize(): invalid projection type " + projType(),
             DgBase::Fatal);

   const DgConverterBase* c1to2 = &(icosaProj->forward());
   const DgConverterBase* c2to3 = new DgProjTriToVertex2DD(projTriRF(), vertexRF());
   const DgConverterBase* c3to4 = new DgVertex2DDToQ2DDConverter(vertexRF(), q2ddRF());
   const DgConverterBase* c4to5 = new DgQ2DDtoIConverter(q2ddRF(), *this);

   const DgConverterBase* c5to4 = new DgQ2DItoDConverter(*this, q2ddRF());
   const DgConverterBase* c4to3 = new DgQ2DDtoVertex2DDConverter(q2ddRF(), vertexRF());
   const DgConverterBase* c3to2 = new DgVertex2DDtoProjTri(vertexRF(), projTriRF());
   const DgConverterBase* c2to1 = &(icosaProj->inverse());

   // done with icosaProj; the fwd/inv converters are in the RFNetwork
   delete icosaProj;

   DgConverterBase* toPlane = new DgPlaneTriProj(projTriRF(), planeRF());

   // create the series converters that will replace the default DgDiscRF
   // converters

   std::vector<const DgConverterBase*> sc;
   sc.push_back(c1to2);
   sc.push_back(c2to3);
   sc.push_back(c3to4);
   sc.push_back(c4to5);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   sc.push_back(c5to4);
   sc.push_back(c4to3);
   sc.push_back(c3to2);
   sc.push_back(c2to1);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   //// now fill in the other connections; begin with from vertexRF and then
   //// connect to it as needed

   // vertexRF -> geoRF
   sc.push_back(c3to2);
   sc.push_back(c2to1);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // vertexRF -> Q2DI
   sc.push_back(c3to4);
   sc.push_back(c4to5);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // vertexRF -> projTriRF is c3to2 above

   // vertexRF -> planeRF
   sc.push_back(c3to2);
   sc.push_back(toPlane);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // vertexRF -> Q2DD is c3to4 above

   /// now do from projTriRF

   // projTriRF -> geoRF is c2to1 above

   // projTriRF -> Q2DI
   sc.push_back(c2to3);
   sc.push_back(network().getConverter(vertexRF(), *this));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // projTriRF -> vertexRF is c2to3 above
   // projTriRF -> planeRF is toPlane above

   // projTriRF -> Q2DD
   sc.push_back(c2to3);
   sc.push_back(c3to4);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   /// do from Q2DD

   // Q2DD -> geoRF
   sc.push_back(c4to3);
   sc.push_back(network().getConverter(vertexRF(), geoRF()));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // Q2DD -> Q2DI is c4to5 above
   // Q2DD -> vertexRF is c4to3 above

   // Q2DD -> projTriRF
   sc.push_back(c4to3);
   sc.push_back(network().getConverter(vertexRF(), projTriRF()));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // Q2DD -> planeRF
   sc.push_back(c4to3);
   sc.push_back(network().getConverter(vertexRF(), planeRF()));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   /// do from Q2DI

   // Q2DI -> geoRF is series converter given above

   // Q2DI -> vertexRF
   sc.push_back(c5to4);
   sc.push_back(c4to3);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // Q2DI -> projTriRF
   sc.push_back(c5to4);
   sc.push_back(network().getConverter(q2ddRF(), projTriRF()));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // Q2DI -> planeRF
   sc.push_back(c5to4);
   sc.push_back(network().getConverter(q2ddRF(), planeRF()));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // Q2DI -> Q2DD is c5to4 above

   /// finally from geoRF

   // geoRF -> Q2DI is series converter given above

   // geoRF -> vertexRF
   sc.push_back(c1to2);
   sc.push_back(c2to3);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // geoRF -> projTriRF is c1to2 above

   // geoRF -> planeRF
   sc.push_back(network().getConverter(geoRF(), vertexRF()));
   sc.push_back(network().getConverter(vertexRF(), planeRF()));
   new DgSeriesConverter(sc, true);
   sc.resize(0);

   // geoRF -> Q2DD
   sc.push_back(c1to2);
   sc.push_back(c2to3);
   sc.push_back(c3to4);
   new DgSeriesConverter(sc, true);
   sc.resize(0);

} // DgIDGGBase::createConverters

////////////////////////////////////////////////////////////////////////////////
void
DgIDGGBase::setVertices (const DgLocation& loc, DgPolygon& vec,
                     int densify) const
{
   vec.clearAddress();
   backFrame().convert(vec);

   DgLocation tLoc(loc);
//cout << "*** " << loc << std::endl;
   convert(&tLoc);
//cout << "**** " << tLoc << std::endl;

   setAddVertices(*getAddress(tLoc), vec, densify);

} // void DgDiscRF::setVertices

////////////////////////////////////////////////////////////////////////////////
void
DgIDGGBase::setVertices (const DgLocation& loc, DgPolygon& vec,
                     int densify, bool edgeCrossings) const
{
   vec.clearAddress();
   backFrame().convert(vec);

   DgLocation tLoc(loc);
   convert(&tLoc);

   setAddVertices(*getAddress(tLoc), vec, densify, edgeCrossings);

} // void DgIDGGBase::setVertices

////////////////////////////////////////////////////////////////////////////////
DgCell*
DgIDGGBase::makeCell (const DgLocation& loc, const std::string& label,
                  int densify, DgGeoSphRF::DgLonWrapMode lonWrapMode,
                  bool unwrapPts, DgDataList* dataList, bool trace,
                  bool edgeCrossings) const
{
   // the address of the cell, not a point within it
   DgLocation* tmpLoc = new DgLocation(loc);
   convert(tmpLoc);

   DgPolygon verts(*this);
   setVertices(*tmpLoc, verts, densify, edgeCrossings);

   // unwrap the cell east/west if applicable
   DgPolygon* unwrappedVerts = new DgPolygon(verts);
   if (trace) dgcout << "before unwrap: " << *unwrappedVerts << "\n";
   int wrapped = DgGeoSphRF::lonWrap(*unwrappedVerts, lonWrapMode);
   if (trace) dgcout << "unwrapped: " << *unwrappedVerts << "\n";

   // wrap the cell center point if the boundary was wrapped
   if (unwrapPts && wrapped) {
      geoRF().convert(tmpLoc);
      DgGeoCoord g = *(geoRF().getAddress(*tmpLoc));
      int testWrap = DgGeoSphRF::lonWrap(g, lonWrapMode);
      if (testWrap) {
         delete tmpLoc;
         tmpLoc = geoRF().makeLocation(g);
      }
   }

   DgCell* cell = new DgCell(geoRF(), label, *tmpLoc, unwrappedVerts,
                             dataList, false);
   delete tmpLoc;

   return cell;

} // DgCell* DgIDGGBase::makeCell

////////////////////////////////////////////////////////////////////////////////
// The icosahedron face edges in the Q2DD plane of a quad (unit edge, origin
// at the quad's vertex) are the three lines through the origin that bound
// the six sub-triangles around it (see
// DgQ2DDtoVertex2DDConverter::compute_subtriangle), out to the neighbouring
// vertices at distance 1, and the quad's far edges a == 1 and b == 1, where
// b = y / sin 60 and a = x + b / 2 (see q2ddFarEdgeRemap).
//
// A cell edge is straight in this plane but bends where it crosses onto
// another face, so without the crossing point the boundary cuts the corner.
// A crossing within crossTol (a fraction of the edge) of either end of an
// edge is that vertex, and is skipped. So is a crossing where the boundary
// does not bend, which lies on the great circle through the edge's ends
// (within bendTol of the edge length): an edge that crosses a face edge
// symmetrically, at right angles at its midpoint, with the gnomonic
// projection. A crossing in a pentagon's missing sub-triangle is kept here
// and dropped with that sub-triangle.
void
DgIDGGBase::insertEdgeCrossings (int quadNum, DgPolygon& vec) const
{
   const long double crossTol = 1.0e-9L;
   const long double faceTol = 1.0e-12L;   // quad units
   const long double bendTol = 1.0e-6L;

   const DgContCartRF* cc = dynamic_cast<const DgContCartRF*>(&vec.rf());
   if (cc == 0) report("DgIDGGBase::insertEdgeCrossings() with non-CCRF",
                       DgBase::Fatal);

   // directions of the three lines through the origin (0, 60 and 120 deg)
   static const DgDVec2D dirs[3] = { DgDVec2D(M_ONE, M_ZERO),
                                     DgDVec2D(M_HALF, M_SIN60),
                                     DgDVec2D(-M_HALF, M_SIN60) };
   auto bCoord = [](const DgDVec2D& p) { return p.y() / M_SIN60; };
   auto aCoord = [&](const DgDVec2D& p) { return p.x() + bCoord(p) / 2.0L; };
   auto opposite = [](long double s1, long double s2)
         { return (s1 < M_ZERO && s2 > M_ZERO) || (s1 > M_ZERO && s2 < M_ZERO); };

   // the unit vector of a point of the plane; false if the point is in a
   // pentagon's missing sub-triangle, where it has no position
   auto sphPt = [&](const DgDVec2D& p, DgDVec3D& out) {
      DgLocation* loc = q2ddRF().makeLocation(DgQ2DDCoord(quadNum, p));
      vertexRF().convert(loc);
      const bool keep = vertexRF().getAddress(*loc)->keep();
      if (keep) {
         geoRF().convert(loc);
         const DgGeoCoord& g = *geoRF().getAddress(*loc);
         out = DgDVec3D::fromLatLon(g.lat(), g.lon());
      }
      delete loc;
      return keep;
   };

   // does the boundary bend at q, between the edge's ends p1 and p2?
   auto bends = [&](const DgDVec2D& p1, const DgDVec2D& p2,
                    const DgDVec2D& q) {
      DgDVec3D a, b, c;
      if (!sphPt(p1, a) || !sphPt(p2, b) || !sphPt(q, c)) return true;
      const DgDVec3D n = a.cross(b);
      const long double nm = n.magnitude();
      if (!(nm > M_ZERO)) return true;
      return fabsl(c.dot(n)) / nm > bendTol * DgDVec3D::angleBetween(a, b);
   };

   DgPolygon out(*cc);
   std::vector<DgAddressBase*>& v0 = vec.addressVec();
   std::vector<DgAddressBase*>& v1 = out.addressVec();
   for (unsigned long i = 0; i < v0.size(); i++)
   {
      const DgDVec2D p1 = dynamic_cast< DgAddress<DgDVec2D>& >(*v0[i]).address();
      const DgDVec2D p2 = dynamic_cast< DgAddress<DgDVec2D>& >(
                                    *v0[(i + 1) % v0.size()]).address();
      v1.push_back(new DgAddress<DgDVec2D>(p1));

      std::vector<long double> ts;

      // the lines through the origin, as far as the neighbouring vertices
      for (int k = 0; k < 3; k++)
      {
         const DgDVec2D& u = dirs[k];
         const long double s1 = u.x() * p1.y() - u.y() * p1.x();
         const long double s2 = u.x() * p2.y() - u.y() * p2.x();
         if (!opposite(s1, s2)) continue;
         const long double t = s1 / (s1 - s2);
         if (DgDVec2D::fracPoint(p1, p2, t).magnitude() <= M_ONE + faceTol)
            ts.push_back(t);
      }

      // the far edge a == 1, for 0 <= b <= 1
      {
         const long double s1 = aCoord(p1) - M_ONE, s2 = aCoord(p2) - M_ONE;
         if (opposite(s1, s2)) {
            const long double t = s1 / (s1 - s2);
            const long double b = bCoord(DgDVec2D::fracPoint(p1, p2, t));
            if (b >= -faceTol && b <= M_ONE + faceTol) ts.push_back(t);
         }
      }

      // the far edge b == 1, for 0 <= a <= 1
      {
         const long double s1 = bCoord(p1) - M_ONE, s2 = bCoord(p2) - M_ONE;
         if (opposite(s1, s2)) {
            const long double t = s1 / (s1 - s2);
            const long double a = aCoord(DgDVec2D::fracPoint(p1, p2, t));
            if (a >= -faceTol && a <= M_ONE + faceTol) ts.push_back(t);
         }
      }

      std::sort(ts.begin(), ts.end());
      for (long double t : ts)
      {
         if (t <= crossTol || t >= M_ONE - crossTol) continue;
         const DgDVec2D q = DgDVec2D::fracPoint(p1, p2, t);
         if (bends(p1, p2, q)) v1.push_back(new DgAddress<DgDVec2D>(q));
      }
   }

   vec = out;

} // void DgIDGGBase::insertEdgeCrossings

////////////////////////////////////////////////////////////////////////////////
void
DgIDGGBase::setAddVertices (const DgQ2DICoord& add, DgPolygon& vec,
                        int densify, bool edgeCrossings) const
{
   DgLocation* tmpLoc = grid2D().makeLocation(add.coord());
//cout << "a: " << *tmpLoc << std::endl;
    DgPolygon dummy(ccFrame());
    vec = dummy;  // force empty RF to allow for network change
    grid2D().setVertices(*tmpLoc, vec);
   delete tmpLoc;

//cout << "A: " << vec << std::endl;
   ccFrame().convert(vec);
//cout << "B: " << vec << std::endl;

   // the points where the edges cross onto another face, so that each
   // densified piece lies on one face
   if (edgeCrossings) insertEdgeCrossings(add.quadNum(), vec);

   // densify
   vec.densify(densify);
//cout << "C: " << vec << std::endl;

   // kludge to jump nets and add the quad number

   DgPolygon tmpVec(q2ddRF());
   std::vector<DgAddressBase*>& v = tmpVec.addressVec();
   for (int i = 0; i < vec.size(); i++)
   {
      v.push_back(new DgAddress<DgQ2DDCoord>(DgQ2DDCoord(add.quadNum(),
                       *(ccFrame().getAddress(vec[i])))));
   }
   vec = tmpVec;

//cout << "D: " << vec << std::endl;

   vertexRF().convert(vec);

//cout << "E: " << vec << std::endl;

   if (!isCongruent() && add.coord() == DgIVec2D(0, 0))
   {
      // we need to explicitly go to vertexRF to look for non-keepers
      // to clip
      std::vector<DgAddressBase*>& vertAdds = vec.addressVec();
      std::vector<DgAddressBase*> newV;
      for (unsigned long i = 0; i < vertAdds.size(); i++) {
         DgAddress<DgVertex2DDCoord>* fullAdd =
                   dynamic_cast< DgAddress<DgVertex2DDCoord>* >(vertAdds[i]);
         DgVertex2DDCoord& vAdd = fullAdd->address();
         if (vAdd.keep()) {
            newV.push_back(vertAdds[i]);
         } else {
            delete vertAdds[i];
         }
      }

      vertAdds.resize(0);
      for (unsigned long i = 0; i < newV.size(); i++) {
         vertAdds.push_back(newV[i]);
      }
   }

   // now convert to the geoRF

//cout << "F: " << vec << std::endl;
   geoRF().convert(&vec);
//cout << "G: " << vec << std::endl;

   dropDuplicatePoints(vec);

   // Release the Kraken... I mean, the vector's pointers:
   dgg::util::release(v);

} // DgIDGGBase::setAddVertices

////////////////////////////////////////////////////////////////////////////////
void
DgIDGGBase::setAddNeighbors (const DgQ2DICoord& add,
                                   DgLocVector& vec) const
{
   DgLocVector ngh2d(grid2D());
   grid2D().setAddNeighbors(add.coord(), ngh2d);
//cout << " >> DgIDGGBase::setAddNeighbors center: " << add << std::endl;
//cout << "  ngh2d: " << ngh2d << std::endl;
//cout << " isCongruent: " << (isCongruent() ? "yes" : "no");

   int q = add.quadNum();
   DgLocVector ngh2dNoDup(*this);
   vec.clearAddress();
   DgIVec2D c;
   for (int i = 0; i < ngh2d.size(); i++)
   {
      DgQ2DICoord c2di(q, *grid2D().getAddress(ngh2d[i]));
//cout << "*** i: " << i << " " << c2di;
      c2di = bndRF().q2dixToQ2di(c2di);
//cout << " -> " << c2di << std::endl;

      // check for duplicates
      bool keeper = true;
      if (!isCongruent() && add.coord() == DgIVec2D(0, 0))
      {
         for (int k = 0; k < ngh2dNoDup.size(); k++)
         {
            const DgQ2DICoord& veci = *this->getAddress(ngh2dNoDup[k]);
//cout << "   " << k << " " << veci << " -> " << (c2di == veci) <<  std::endl;
            if (c2di == veci)
            {
               keeper = false;
               break;
            }
         }
      }

      if (keeper)
      {
         DgLocation* tmpLoc = this->makeLocation(c2di);
         ngh2dNoDup.push_back(*tmpLoc);
         delete tmpLoc;
      }
   }

//cout << "ngh2dNoDup: " << ngh2dNoDup << std::endl;
   // now build the vector; the push_back will take care of converting
   for (int i = 0; i < ngh2dNoDup.size(); i++)
      vec.push_back(ngh2dNoDup[i]);

//cout << "final neigh vec for add: " << add << std::endl;
//cout << vec << std::endl;
//cout << "-------" << std::endl;

}


////////////////////////////////////////////////////////////////////////////////
void
DgIDGGBase::setAddNeighborsBdry2 (const DgQ2DICoord& add,
                                   DgLocVector& vec) const
{
   DgLocVector ngh2d(grid2D());
   grid2D().setAddNeighborsBdry2(add.coord(), ngh2d);
//cout << " >> DgIDGGBase::setAddNeighborsBdry2:  ngh2d: " << std::endl;
//cout << ngh2d << std::endl;

   int q = add.quadNum();
   DgLocVector ngh2dNoDup(*this);
   vec.clearAddress();
   DgIVec2D c;
   for (int i = 0; i < ngh2d.size(); i++)
   {
      DgQ2DICoord c2di(q, *grid2D().getAddress(ngh2d[i]));
//cout << "*** i: " << i << " " << c2di;
      c2di = bndRF().q2dixToQ2di(c2di);
//cout << " -> " << c2di << std::endl;

      // check for duplicates
      bool keeper = true;
      if (!isCongruent() && add.coord() == DgIVec2D(0, 0))
      {
         for (int k = 0; k < ngh2dNoDup.size(); k++)
         {
            const DgQ2DICoord& veci = *this->getAddress(ngh2dNoDup[k]);
//cout << "   " << k << " " << veci << " -> " << (c2di == veci) <<  std::endl;
            if (c2di == veci)
            {
               keeper = false;
               break;
            }
         }
      }

      if (keeper)
      {
         DgLocation* tmpLoc = this->makeLocation(c2di);
         ngh2dNoDup.push_back(*tmpLoc);
         delete tmpLoc;
      }
   }

//cout << "ngh2dNoDup: " << ngh2dNoDup << std::endl;
   // now build the vector; the push_back will take care of converting
   for (int i = 0; i < ngh2dNoDup.size(); i++)
      vec.push_back(ngh2dNoDup[i]);

//cout << "vec: " << vec << std::endl;

} // DgIDGGBase::setAddNeighborsBdry2

////////////////////////////////////////////////////////////////////////////////
/*
const DgHierNdxSystemRFSBase*
DgIDGGBase::zXSystemBase (void) const
{ return static_cast<const DgHierNdxSystemRFSBase*>(zXSystem_); }
 */

///////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
