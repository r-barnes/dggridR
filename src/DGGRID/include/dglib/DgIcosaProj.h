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
// DgIcosaProj.h: DgIcosaProj class definitions
//
////////////////////////////////////////////////////////////////////////////////

#ifndef DGICOSA_PROJ_H
#define DGICOSA_PROJ_H

#include <dglib/Dg2WayConverter.h>
#include <dglib/DgConverter.h>
#include <dglib/DgGeoSphRF.h>
#include <dglib/DgProjTriRF.h>

////////////////////////////////////////////////////////////////////////////////
class DgIcosaProj : public Dg2WayConverter {

   public:

      static const DgProjTriRF* requireProjTriRF (const DgRFBase* rf,
                                                  const char* who)
      {
         const DgProjTriRF* p = dynamic_cast<const DgProjTriRF*>(rf);
         if (!p)
            ::report(std::string(who) + "(): frame not of type DgProjTriRF",
                     DgBase::Fatal);
         return p;
      }

   protected:

      DgIcosaProj (const DgConverter<DgGeoCoord, long double,
                            DgProjTriCoord, long double>& forward,
                   const DgConverter<DgProjTriCoord, long double,
                            DgGeoCoord, long double>& inverse)
         : Dg2WayConverter (forward, inverse) {}
};

////////////////////////////////////////////////////////////////////////////////
// Policy-based forward (Fwd == true) and inverse (Fwd == false) converter for
// icosahedral projections. Kernel must be constructible from `const DgProjTriRF&`
// and provide:
//   DgProjTriCoord forward (const DgGeoCoord&) const;
//   DgGeoCoord     inverse (const DgProjTriCoord&) const;
// The inverse specialization normalizes the returned DgGeoCoord.
template <class Kernel, bool Fwd>
class DgIcosaProjConverter;

template <class Kernel>
class DgIcosaProjConverter<Kernel, true>
   : public DgConverter<DgGeoCoord, long double, DgProjTriCoord, long double> {

   public:

      DgIcosaProjConverter (const DgRF<DgGeoCoord, long double>& geoRF,
                            const DgRF<DgProjTriCoord, long double>& projTriRF)
         : DgConverter<DgGeoCoord, long double, DgProjTriCoord, long double>(
              geoRF, projTriRF),
           pProjTriRF_(DgIcosaProj::requireProjTriRF(&toFrame(),
                                                     "DgIcosaProjConverter<Fwd>")),
           kernel_(*pProjTriRF_) {}

      const DgProjTriRF& projTriRF (void) const { return *pProjTriRF_; }

      virtual DgProjTriCoord convertTypedAddress (const DgGeoCoord& addIn) const
      {
         return kernel_.forward(addIn);
      }

   private:

      const DgProjTriRF* pProjTriRF_;
      Kernel kernel_;
};

template <class Kernel>
class DgIcosaProjConverter<Kernel, false>
   : public DgConverter<DgProjTriCoord, long double, DgGeoCoord, long double> {

   public:

      DgIcosaProjConverter (const DgRF<DgProjTriCoord, long double>& projTriRF,
                            const DgRF<DgGeoCoord, long double>& geoRF)
         : DgConverter<DgProjTriCoord, long double, DgGeoCoord, long double>(
              projTriRF, geoRF),
           pProjTriRF_(DgIcosaProj::requireProjTriRF(&fromFrame(),
                                                     "DgIcosaProjConverter<Inv>")),
           kernel_(*pProjTriRF_) {}

      const DgProjTriRF& projTriRF (void) const { return *pProjTriRF_; }

      virtual DgGeoCoord convertTypedAddress (const DgProjTriCoord& addIn) const
      {
         DgGeoCoord geoPt = kernel_.inverse(addIn);
         geoPt.normalize();
         return geoPt;
      }

   private:

      const DgProjTriRF* pProjTriRF_;
      Kernel kernel_;
};

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
#endif
