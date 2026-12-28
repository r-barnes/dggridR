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
// DgDVec2D.cpp: DgDVec2D class implementation
//
////////////////////////////////////////////////////////////////////////////////

#include <cfloat>

#include <dglib/DgBase.h>
#include <dglib/DgDVec2D.h>
#include <dglib/DgDVec3D.h>
#include <dglib/DgUtil.h>

////////////////////////////////////////////////////////////////////////////////

const DgDVec2D DgDVec2D::undefDgDVec2D(DBL_MAX, DBL_MAX);

////////////////////////////////////////////////////////////////////////////////
DgDVec2D::DgDVec2D (const DgDVec3D& pt) : x_ (pt.x()), y_ (pt.y()) {}

////////////////////////////////////////////////////////////////////////////////
DgDVec2D&
DgDVec2D::operator= (const DgDVec3D& pt)
{
   x_ = pt.x();
   y_ = pt.y();

   return *this;

} // DgDVec2D& DgDVec2D::operator=

////////////////////////////////////////////////////////////////////////////////
const char*
DgDVec2D::fromString (const char* str, char delimiter)
{
   dgg::util::Tokenizer tok(str, delimiter);

   long double xIn = 0.0L;
   if (!tok.nextLongDouble(xIn))
   {
      ::report("DgDVec2D::fromString() invalid value in string " +
               tok.lastTokenForMsg(), DgBase::Fatal);
      return nullptr;
   }

   long double yIn = 0.0L;
   if (!tok.nextLongDouble(yIn))
   {
      ::report("DgDVec2D::fromString() invalid value in string " +
               tok.lastTokenForMsg(), DgBase::Fatal);
      return nullptr;
   }

   setX(xIn);
   setY(yIn);

   return tok.rest();
} // const char* DgDVec2D::fromString

////////////////////////////////////////////////////////////////////////////////
