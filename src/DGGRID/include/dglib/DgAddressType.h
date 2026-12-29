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
// DgAddressType.h: discrete grid address types enum definitions
//
////////////////////////////////////////////////////////////////////////////////

#ifndef DGADDRESSTYPE_H
#define DGADDRESSTYPE_H

#include <iostream>
#include <dglib/DgUtil.h>

namespace dgg { namespace addtype {

enum DgAddressType { Geo, Plane, ProjTri, Q2DD, Q2DI, SeqNum, Vertex2DD, HierNdx,
    InvalidAddressType
};

constexpr const char* const addTypeStrings[] = { "GEO", "PLANE", "PROJTRI", "Q2DD",
    "Q2DI", "SEQNUM", "VERTEX2DD", "HIERNDX",
    "NONE"
};

enum DgHierNdxSysType { Z7, ZOrder, Z3, H3, Quadtree, InvalidHierNdxSysType };
constexpr const char* const hierNdxSysTypeStrings[] = {
    "Z7", "ZORDER", "Z3", "H3", "QUADTREE", "NONE"
};

enum DgHierNdxFormType { Int64, DigitString, InvalidHierNdxFormType };
constexpr const char* const hierNdxFormTypeStrings[] = {
    "INT64", "DIGIT_STRING", "NONE"
};

/// Return the valid choices for address types (excludes the "NONE" sentinel).
inline std::vector<std::string> addressTypeChoices()
{
    std::vector<std::string> v;
    for (int i = 0; i < InvalidAddressType; ++i)
        v.push_back(addTypeStrings[i]);
    return v;
}

/// Return address types that DGGRID can convert from (PLANE is output-only).
inline std::vector<std::string> inputAddressTypeChoices()
{
    std::vector<std::string> v;
    for (int i = 0; i < InvalidAddressType; ++i)
        if (i != Plane)
            v.push_back(addTypeStrings[i]);
    return v;
}

/// Return the valid choices for hierarchical index systems (excludes "NONE").
inline std::vector<std::string> hierNdxSysTypeChoices()
{
    std::vector<std::string> v;
    for (int i = 0; i < InvalidHierNdxSysType; ++i)
        v.push_back(hierNdxSysTypeStrings[i]);
    return v;
}

/// Return the valid choices for hierarchical index forms (excludes "NONE").
inline std::vector<std::string> hierNdxFormTypeChoices()
{
    std::vector<std::string> v;
    for (int i = 0; i < InvalidHierNdxFormType; ++i)
        v.push_back(hierNdxFormTypeStrings[i]);
    return v;
}

DgAddressType stringToAddressType (const std::string& str);
const std::string& to_string (DgAddressType t);

DgHierNdxSysType stringToHierNdxSysType (const std::string& str);
const std::string& to_string (DgHierNdxSysType t);

DgHierNdxFormType stringToHierNdxFormType (const std::string& str);
const std::string& to_string (DgHierNdxFormType  t);

////////////////////////////////////////////////////////////////////////////////
inline std::ostream&
operator<< (std::ostream& stream, DgAddressType obj)
{
   return stream << to_string(obj);

} // std::ostream& operator<<

////////////////////////////////////////////////////////////////////////////////
inline std::ostream&
operator<< (std::ostream& stream, DgHierNdxSysType obj)
{
   return stream << to_string(obj);

} // std::ostream& operator<<

////////////////////////////////////////////////////////////////////////////////
inline std::ostream&
operator<< (std::ostream& stream, DgHierNdxFormType obj)
{
   return stream << to_string(obj);

} // std::ostream& operator<<

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

}} // namespace dgg::addtype

#endif
