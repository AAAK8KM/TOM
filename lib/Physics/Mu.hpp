#ifndef physics_mu_hpp__
#define physics_mu_hpp__

#include "constants.hpp"
#include <Ephemerid.hpp>

// Gravitational parameter in m^3/s^2, or 0 if it cannot be found.
// Header values are AU^3/day^2 with the JPL DE names (GMS, GM1..GM9, GMB,
// EMRAT), checked on de405.bin only. Earth and Moon come from GMB and EMRAT.
// Mars..Neptune centres return the planet-system value, moons included.
inline double mu(const Ephemerid &eph, CelestialBody body) noexcept {
  const double au = eph.constant("AU") * 1e3;
  const double k = au * au * au / (secondsInDay * secondsInDay);

  switch (body) {
  case CelestialBody::Sun:
    return k * eph.constant("GMS");
  case CelestialBody::BMercury:
  case CelestialBody::Mercury:
    return k * eph.constant("GM1");
  case CelestialBody::BVenus:
  case CelestialBody::Venus:
    return k * eph.constant("GM2");
  case CelestialBody::BEarth:
    return k * eph.constant("GMB");
  case CelestialBody::Earth:
  case CelestialBody::Moon: {
    const double emrat = eph.constant("EMRAT");
    if (emrat <= 0)
      return 0;
    const double gmb = k * eph.constant("GMB");
    return body == CelestialBody::Earth ? gmb * emrat / (1 + emrat)
                                        : gmb / (1 + emrat);
  }
  case CelestialBody::BMars:
  case CelestialBody::Mars:
    return k * eph.constant("GM4");
  case CelestialBody::BJupiter:
  case CelestialBody::Jupiter:
    return k * eph.constant("GM5");
  case CelestialBody::BSaturn:
  case CelestialBody::Saturn:
    return k * eph.constant("GM6");
  case CelestialBody::BUranus:
  case CelestialBody::Uranus:
    return k * eph.constant("GM7");
  case CelestialBody::BNeptune:
  case CelestialBody::Neptune:
    return k * eph.constant("GM8");
  }
  return 0;
}

#endif
