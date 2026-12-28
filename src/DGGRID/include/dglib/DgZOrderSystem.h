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
// DgZOrderSystem.h: DgZOrderSystem class definitions
//
////////////////////////////////////////////////////////////////////////////////

#ifndef DGZOrderSYSTEM_H
#define DGZOrderSYSTEM_H

#include <dglib/DgHierNdxSystemRFS.h>
#include <dglib/DgZOrderRF.h>
#include <dglib/DgZOrderStringRF.h>

////////////////////////////////////////////////////////////////////////////////
class DgZOrderSystem : public DgHierNdxSystemRFS<DgZOrderRF, DgZOrderStringRF> {

   public:

      static DgZOrderSystem* makeSystem (const DgIDGGSBase& dggsIn, bool extModeIntIn = true,
                             const std::string& nameIn = "ZOrderSystem") {
          return new DgZOrderSystem (dggsIn, extModeIntIn, nameIn);
      }

      // Validate a ZORDER DIGIT_STRING index for a grid of resolution res:
      // a two-digit quad number, exactly res digits (0-2 for aperture 3,
      // 0-3 for aperture 4). Quads 00 and 11 are allowed only when
      // hasPoleQuads (hexagon grids), and then only with all-zero digits;
      // otherwise the quad must be 01-10. Reports Fatal on any violation;
      // returns the quad number.
      static int validateString (const std::string& value, int res,
                                 int aperture, bool hasPoleQuads);

   protected:

     DgZOrderSystem (const DgIDGGSBase& dggsIn, bool extModeIntIn = true,
                 const std::string& nameIn = "ZOrderSystem");

     // default methods quantize via string representation; redefine to
     // get different behavior
     //virtual DgHierNdx quantify (const DgQ2DICoord& point) const;
     //virtual DgQ2DICoord invQuantify (const DgHierNdx& add) const;

     // abstract methods from above

     virtual DgHierNdxIntCoord toIntCoord (const DgHierNdxStringCoord& c,
                                           int gridRes) const;
     virtual DgHierNdxStringCoord toStringCoord (const DgHierNdxIntCoord& c,
                                                 int gridRes) const;
     virtual void setAddNdxParent (const DgResAdd<DgHierNdx>& add,
                                   DgLocation& parent) const;
     virtual void setAddNdxChildren (const DgResAdd<DgHierNdx>& add,
                                     DgLocVector& children) const;
};

#endif
