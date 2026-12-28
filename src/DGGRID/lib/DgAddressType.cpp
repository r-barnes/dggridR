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
// DgAddressType.cpp: DgAddressType enum function implementation
//
////////////////////////////////////////////////////////////////////////////////

#include <dglib/DgAddressType.h>

#include <cmath>

namespace dgg { namespace addtype {

////////////////////////////////////////////////////////////////////////////////
DgAddressType stringToAddressType (const std::string& str) {
   for (int i = 0; i < InvalidAddressType; i++)
      if (str == addTypeStrings[i]) return static_cast<DgAddressType>(i);

   return InvalidAddressType;
}

////////////////////////////////////////////////////////////////////////////////
const std::string& to_string (DgAddressType t) {
   static const std::string strs[] = {
      addTypeStrings[0], addTypeStrings[1], addTypeStrings[2],
      addTypeStrings[3], addTypeStrings[4], addTypeStrings[5],
      addTypeStrings[6], addTypeStrings[7], addTypeStrings[8]
   };
   if (t >= 0 && t <= InvalidAddressType) return strs[t];
   return strs[InvalidAddressType];
}

////////////////////////////////////////////////////////////////////////////////
DgHierNdxSysType stringToHierNdxSysType (const std::string& str) {
   for (int i = 0; i < static_cast<int>(DgHierNdxSysType::InvalidHierNdxSysType); i++)
      if (str == hierNdxSysTypeStrings[i]) return static_cast<DgHierNdxSysType>(i);

   return DgHierNdxSysType::InvalidHierNdxSysType;
}

////////////////////////////////////////////////////////////////////////////////
const std::string& to_string (DgHierNdxSysType t) {
   static const std::string strs[] = {
      hierNdxSysTypeStrings[0], hierNdxSysTypeStrings[1],
      hierNdxSysTypeStrings[2], hierNdxSysTypeStrings[3],
      hierNdxSysTypeStrings[4], hierNdxSysTypeStrings[5]
   };
   const int idx = static_cast<int>(t);
   if (idx >= 0 && idx <= static_cast<int>(DgHierNdxSysType::InvalidHierNdxSysType))
      return strs[idx];
   return strs[static_cast<int>(DgHierNdxSysType::InvalidHierNdxSysType)];
}

////////////////////////////////////////////////////////////////////////////////
DgHierNdxFormType stringToHierNdxFormType (const std::string& str) {
   for (int i = 0; i < InvalidHierNdxFormType; i++)
      if (str == hierNdxFormTypeStrings[i]) return static_cast<DgHierNdxFormType>(i);

   return InvalidHierNdxFormType;
}

////////////////////////////////////////////////////////////////////////////////
const std::string& to_string (DgHierNdxFormType t) {
   static const std::string strs[] = {
      hierNdxFormTypeStrings[0], hierNdxFormTypeStrings[1],
      hierNdxFormTypeStrings[2]
   };
   if (t >= 0 && t <= InvalidHierNdxFormType) return strs[t];
   return strs[InvalidHierNdxFormType];
}

}} // namespace dgg::addtype
