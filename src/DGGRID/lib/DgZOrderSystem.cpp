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
// DgZOrderSystem.cpp: DgZOrderSystem class implementation
//
////////////////////////////////////////////////////////////////////////////////

//#define __STDC_FORMAT_MACROS
//#include <inttypes.h>
//#include <cmath>
//#include <climits>
//#include <cfloat>
//#include <string.h>

#include <dglib/DgHierNdx.h>
#include <dglib/DgZOrderSystem.h>
#include <dglib/DgHierNdxRF.h>
#include <dglib/DgHierNdxSystemRF.h>
#include <dglib/DgIVec3D.h>

class DgIDGGSBase;

/** max ZORDER resolution */
#define MAX_ZORDER_RES 30

/** The number of bits in a ZOrder index. */
#define ZORDER_NUM_BITS 64

/** The bit offset of the max resolution digit in a ZOrder index. */
#define ZORDER_MAX_OFFSET 63

/** The bit offset of the quad number in a ZOrder index. */
#define ZORDER_QUAD_OFFSET 60

/** 1's in the 4 quad number bits, 0's everywhere else. */
#define ZORDER_QUAD_MASK ((uint64_t)(15) << ZORDER_QUAD_OFFSET)

/** 0's in the 4 mode bits, 1's everywhere else. */
#define ZORDER_QUAD_MASK_NEGATIVE (~ZORDER_QUAD_MASK)

/** The number of bits in a single ZORDER resolution digit. */
#define ZORDER_PER_DIGIT_OFFSET 2

/** 1's in the 2 bits of highest res digit bits, 0's everywhere else. */
#define ZORDER_DIGIT_MASK ((uint64_t)(3))

/** Gets the integer quad number of a ZOrder index. */
#define ZORDER_GET_QUADNUM(z) ((int)((((z)&ZORDER_QUAD_MASK) >> ZORDER_QUAD_OFFSET)))

/** Sets the integer mode of z to v. */
#define ZORDER_SET_QUADNUM(z, v) \
    (z) = (((z)&ZORDER_QUAD_MASK_NEGATIVE) | (((uint64_t)(v)) << ZORDER_QUAD_OFFSET))

/** Gets the resolution res integer digit of z. */
#define ZORDER_GET_INDEX_DIGIT(z, res)                                        \
    ((int)((((z) >> ((MAX_ZORDER_RES - (res)) * ZORDER_PER_DIGIT_OFFSET)) & \
                  ZORDER_DIGIT_MASK)))

/** Sets the resolution res digit of z to the integer digit */
#define ZORDER_SET_INDEX_DIGIT(z, res, digit)                                  \
    (z) = (((z) & ~((ZORDER_DIGIT_MASK                                        \
                       << ((MAX_ZORDER_RES - (res)) * ZORDER_PER_DIGIT_OFFSET)))) | \
            (((uint64_t)(digit))                                            \
             << ((MAX_ZORDER_RES - (res)) * ZORDER_PER_DIGIT_OFFSET)))

////////////////////////////////////////////////////////////////////////////////
DgZOrderSystem::DgZOrderSystem (const DgIDGGSBase& dggsIn, bool extModeIntIn, const std::string& nameIn)
   : DgHierNdxSystemRFS<DgZOrderRF, DgZOrderStringRF>(dggsIn, extModeIntIn, nameIn)
{

}

////////////////////////////////////////////////////////////////////////////////
int
DgZOrderSystem::validateString (const std::string& value, int res,
                                int aperture, bool hasPoleQuads)
{
   const int minQuad = hasPoleQuads ? 0 : 1;
   const int maxQuad = hasPoleQuads ? 11 : 10;
   const std::string quadRange = hasPoleQuads ? "00 through 11"
                                              : "01 through 10";
   if (value.size() < 2 || value[0] < '0' || value[0] > '9' ||
         value[1] < '0' || value[1] > '9' ||
         (value[0] - '0') * 10 + (value[1] - '0') < minQuad ||
         (value[0] - '0') * 10 + (value[1] - '0') > maxQuad)
      ::report("ZORDER index must begin with a two-digit quad number " +
               quadRange + " for this grid: " + value, DgBase::Fatal);

   const int quadNum = (value[0] - '0') * 10 + (value[1] - '0');

   if (value.size() != static_cast<std::size_t>(res) + 2)
      ::report("ZORDER index " + value + " must have exactly " +
               dgg::util::to_string(res) + " digits after the two-digit "
               "quad number; got " +
               dgg::util::to_string((int) value.size() - 2), DgBase::Fatal);

   const char maxDigit = (aperture == 3) ? '2' : '3';
   for (std::size_t k = 2; k < value.size(); ++k) {
      if (value[k] < '0' || value[k] > maxDigit)
         ::report("ZORDER index " + value + " has an invalid digit; "
                  "digits must be 0 through " + std::string(1, maxDigit),
                  DgBase::Fatal);
      if ((quadNum == 0 || quadNum == 11) && value[k] != '0')
         ::report("ZORDER index " + value + " is not a valid cell: quads 00 "
                  "and 11 each contain a single cell with all digits 0",
                  DgBase::Fatal);
   }

   return quadNum;
}

////////////////////////////////////////////////////////////////////////////////
DgHierNdxIntCoord
DgZOrderSystem::toIntCoord (const DgHierNdxStringCoord& addIn, int gridRes) const
{
    std::string addstr = addIn.valString();
    const int quadNum = validateString(addstr, gridRes,
                           (int) dggs().aperture(),
                           dggs().idggBase(0).gridTopo() == Hexagon);
    if (addstr.size() - 2 > MAX_ZORDER_RES) {
     report("DgZOrderSystem::toIntCoord(): "
        " input resolution exceeds max ZOrder resolution of 30", DgBase::Fatal);
    }

    uint64_t z = 0;

    // add the quad number (validated above) to the val
    ZORDER_SET_QUADNUM(z, quadNum);

    int index = 2; // skip the two quad digits

    // the rest is the radix string (length validated above)
    std::string radStr = addstr.substr(index);

    int r = 1;
    for (const char& digit: radStr) {
       int d = digit - '0'; // convert to int
       ZORDER_SET_INDEX_DIGIT(z, r, d);
       r++;
    }

    DgHierNdxIntCoord coord;
    coord.setValue(z);

    return coord;
}

////////////////////////////////////////////////////////////////////////////////
DgHierNdxStringCoord
DgZOrderSystem::toStringCoord (const DgHierNdxIntCoord& addIn, int gridRes) const
{
    uint64_t z = addIn.value();

    int quadNum = ZORDER_GET_QUADNUM(z);
    std::string s = dgg::util::to_string(quadNum, 2);

    for (int r = 1; r <= gridRes; r++) {
       // get the integer digit
       char d = ZORDER_GET_INDEX_DIGIT(z, r);
       // convert to char
       d += '0';
       // append to index string
       s += d;
    }

    DgHierNdxStringCoord zStr;
    zStr.setValue(s);

    return zStr;
}

////////////////////////////////////////////////////////////////////////////////
void
DgZOrderSystem::setAddNdxParent (const DgResAdd<DgHierNdx>& add,
                                   DgLocation& parent) const
{
    // res has already been verified by the caller
    int pRes = add.res() - 1;
    std::string addStr = add.address().strNdx().value();
    std::string pStr = addStr.substr(0, addStr.size() - 1);

    // build the parent address
    DgResAdd<DgHierNdx> pAdd;
    initNdxFromString(pAdd, pRes, pStr);
    forceAddress(&parent, pAdd);
}

////////////////////////////////////////////////////////////////////////////////
void
DgZOrderSystem::setAddNdxChildren (const DgResAdd<DgHierNdx>& add,
                                     DgLocVector& children) const
{
    int chdRes = add.res() + 1;
    std::string valStr = add.address().strNdx().value();

    // first get the base cell number
    std::string quadStr = valStr.substr(0, 2);
    if (quadStr[0] == '0') // leading 0
          quadStr = quadStr.substr(1, 1);
      int quadNum = std::stoi(quadStr);
      if (quadNum < 0 || quadNum > 11) {
           report("DgZOrderSystem::setAddNdxChildren(): "
              "index has invalid base cell number", DgBase::Fatal);
     }

    // KEVIN: this should all be done with integers and c_str's

    // one child per digit, except that the single cell of quads 0 and 11
    // has only the digit 0 child
    int numDigits = (quadNum == 0 || quadNum == 11) ? 1 : (int) dggs().aperture();

    children.clearAddress();
    std::vector<DgAddressBase*>& v = children.addressVec();
    for (int i = 0; i < numDigits; i++) {
        // build the child address
        std::string chdStr = valStr + std::to_string(i);
        DgResAdd<DgHierNdx> chdAdd;
        initNdxFromString(chdAdd, chdRes, chdStr);

        v.push_back(new DgAddress<DgResAdd<DgHierNdx>>(chdAdd));
    }
}

////////////////////////////////////////////////////////////////////////////////
