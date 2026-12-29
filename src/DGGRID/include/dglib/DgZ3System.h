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
// DgZ3System.h: DgZ3System class definitions
//
////////////////////////////////////////////////////////////////////////////////

#ifndef DGZ3SYSTEM_H
#define DGZ3SYSTEM_H

#include <dglib/DgHierNdxSystemRFS.h>
#include <dglib/DgZ3RF.h>
#include <dglib/DgZ3StringRF.h>

////////////////////////////////////////////////////////////////////////////////
class DgZ3System : public DgHierNdxSystemRFS<DgZ3RF, DgZ3StringRF> {

   public:

      static int defaultInvalidDigit;

      static DgZ3System* makeSystem (const DgIDGGSBase& dggsIn, bool extModeIntIn = true,
                             const std::string& nameIn = "Z3System") {
          return new DgZ3System (dggsIn, extModeIntIn, nameIn);
      }

      // Validate a Z3 DIGIT_STRING index for a grid of resolution res:
      // a two-digit quad number 00-11, exactly res digits 0-2, and all-zero
      // digits in the single-cell quads 00 and 11. Reports Fatal on any
      // violation; returns the quad number.
      static int validateString (const std::string& value, int res);

   protected:

     DgZ3System (const DgIDGGSBase& dggsIn, bool extModeIntIn = true,
                 const std::string& nameIn = "Z3System");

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
