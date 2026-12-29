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
// DgZ7System.h: DgZ7System class definitions
//
////////////////////////////////////////////////////////////////////////////////

#ifndef DGZ7SYSTEM_H
#define DGZ7SYSTEM_H

#include <dglib/DgHierNdxSystemRFS.h>
#include <dglib/DgZ7RF.h>
#include <dglib/DgZ7StringRF.h>

////////////////////////////////////////////////////////////////////////////////
class DgZ7System : public DgHierNdxSystemRFS<DgZ7RF, DgZ7StringRF> {

   public:

      static DgZ7System* makeSystem (const DgIDGGSBase& dggsIn, bool extModeIntIn = true,
                             const std::string& nameIn = "Z7System") {
          return new DgZ7System (dggsIn, extModeIntIn, nameIn);
      }

      // Validate a Z7 DIGIT_STRING index for a grid of resolution res:
      // a two-digit base cell number 00-11, exactly res digits 0-6, and a
      // first nonzero digit that is not the pentagon skip digit (2 for base
      // cells 0-5, 5 for base cells 6-11). Reports Fatal on any violation;
      // returns the base cell number.
      static int validateString (const std::string& value, int res);

   protected:

     DgZ7System (const DgIDGGSBase& dggsIn, bool extModeIntIn = true,
                 const std::string& nameIn = "Z7System");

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
