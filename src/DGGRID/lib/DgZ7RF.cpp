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
// DgZ7RF.cpp: DgZ7RF class implementation
//
////////////////////////////////////////////////////////////////////////////////

#define __STDC_FORMAT_MACROS
#include <inttypes.h>
#include <cmath>
#include <climits>
#include <cfloat>
#include <string.h>

#include <dglib/DgZ7RF.h>
#include <dglib/DgZ7System.h>

////////////////////////////////////////////////////////////////////////////////
DgZ7RF::DgZ7RF (const DgHierNdxSystemRFBase& sysIn, int resIn, const std::string& nameIn)
    : DgHierNdxIntRF(sysIn, resIn, nameIn)
{
}

////////////////////////////////////////////////////////////////////////////////
const char*
DgZ7RF::str2add (DgHierNdxIntCoord* add, const char* str, char delimiter) const
{
   dgg::util::Tokenizer tok(str, delimiter);

   uint64_t val = 0;
   if (!tok.nextHex64(val)) {
      report("DgZ7RF::str2add(): invalid Z7 index", DgBase::Fatal);
      return nullptr;
   }

   if (add) add->setValue(val);

   return tok.rest();

} // const char* DgZ7RF::str2add

////////////////////////////////////////////////////////////////////////////////
DgHierNdxIntCoord
DgZ7RF::quantify (const DgQ2DICoord& point) const
{
   // use string form to quantify
   DgHierNdxStringCoord strC = system().pStrRF()->quantify(point);
   DgHierNdxIntCoord c = system().toIntCoord(strC);

   return c;
}

////////////////////////////////////////////////////////////////////////////////
DgQ2DICoord
DgZ7RF::invQuantify (const DgHierNdxIntCoord& add) const
{
   // via string form
   DgHierNdxStringCoord strC = system().toStringCoord(add);
   DgQ2DICoord q = system().pStrRF()->invQuantify(strC);
   return q;
}

////////////////////////////////////////////////////////////////////////////////
