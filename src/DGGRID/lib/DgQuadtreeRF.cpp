/*******************************************************************************
    Copyright (C) 2026 Kevin Sahr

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

#include <dglib/DgQuadtreeRF.h>
#include <dglib/DgQuadtreeSystem.h>

DgHierNdxIntCoord
DgQuadtreeRF::quantify (const DgQ2DICoord& point) const
{
   return system().toIntCoord(system().strRF()->quantify(point));
}

DgQ2DICoord
DgQuadtreeRF::invQuantify (const DgHierNdxIntCoord& add) const
{
   return system().strRF()->invQuantify(system().toStringCoord(add));
}

const char*
DgQuadtreeRF::str2add (DgHierNdxIntCoord* add, const char* str, char delimiter) const
{
   DgQuadtreeSystem::validateResolution(res());
   if (!str || !*str) {
      report("QUADTREE requires a hexadecimal index", DgBase::Fatal);
      return nullptr;
   }
   dgg::util::Tokenizer tok(str, delimiter);
   const char* start = nullptr;
   std::size_t length = 0;
   if (!tok.nextToken(start, length) || length > 16) {
      report("QUADTREE INT64 requires 1 through 16 hexadecimal characters", DgBase::Fatal);
      return nullptr;
   }
   uint64_t value = 0;
   for (std::size_t i = 0; i < length; ++i) {
      const char c = start[i];
      int digit = -1;
      if (c >= '0' && c <= '9') digit = c - '0';
      else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
      else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
      if (digit < 0) {
         report("QUADTREE INT64 contains an invalid hexadecimal character", DgBase::Fatal);
         return nullptr;
      }
      value = (value << 4) | static_cast<uint64_t>(digit);
   }
   DgHierNdxIntCoord coord(value);
   system().toStringCoord(coord); // validate root and resolution-dependent padding
   if (add) *add = coord;
   return tok.rest();
}
