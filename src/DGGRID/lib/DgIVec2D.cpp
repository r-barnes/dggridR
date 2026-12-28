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
// DgIVec2D.cpp: DgIVec2D class implementation
//
////////////////////////////////////////////////////////////////////////////////

#include <climits>

#include <dglib/DgBase.h>
#include <dglib/DgIVec2D.h>
#include <dglib/DgUtil.h>

////////////////////////////////////////////////////////////////////////////////

const DgIVec2D DgIVec2D::undefDgIVec2D(INT_MAX, INT_MAX);

////////////////////////////////////////////////////////////////////////////////
const char*
DgIVec2D::fromString (const char* str, char delimiter)
{
   dgg::util::Tokenizer tok(str, delimiter);

   long long int iIn = 0;
   if (!tok.nextLLong(iIn))
   {
      ::report("DgIVec2D::fromString() invalid value in string " +
               tok.lastTokenForMsg(), DgBase::Fatal);
      return nullptr;
   }

   long long int jIn = 0;
   if (!tok.nextLLong(jIn))
   {
      ::report("DgIVec2D::fromString() invalid value in string " +
               tok.lastTokenForMsg(), DgBase::Fatal);
      return nullptr;
   }

   setI(iIn);
   setJ(jIn);

   return tok.rest();

} // const char* DgIVec2D::fromString

////////////////////////////////////////////////////////////////////////////////
