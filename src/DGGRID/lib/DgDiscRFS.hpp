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
// DgDiscRFS.hpp: DgDiscRFS template class definition.
//
////////////////////////////////////////////////////////////////////////////////

#include <dglib/DgRF.h>

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////
//
template<class A, class B, class DB>
const char*
DgDiscRFS<A, B, DB>::str2add (DgResAdd<A>* add, const char* str,
                              char delimiter) const
{
   dgg::util::Tokenizer tok(str, delimiter);

   // get the resolution
   int res = -1;
   if (!tok.nextInt(res) || res < 0 || res >= this->nRes())
   {
      ::report("DgDiscRFS<A, B, DB>::str2add() invalid res string " +
               tok.lastTokenForMsg(), DgBase::Fatal);
      return nullptr;
   }

   // now get the address
   DgLocation tloc(*this->grids()[res]);
   const char* tmp = tloc.fromString(tok.rest(), delimiter);
   const A& subAdd = *this->grids()[res]->getAddress(tloc);
   if (add) *add = DgResAdd<A>(subAdd, res);

   return tmp;

} // const char* DgDiscRFS::str2add

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
