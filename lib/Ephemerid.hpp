#ifndef ephemerid_hpp__
#define ephemerid_hpp__

#include "Time/Time.hpp"
#include <Eigen/Core>
#include <Frames/Frames.hpp>
#include <calceph/calceph.h>
#include <string>

// NAIF ID target numbers for calceph_compute (pass CALCEPH_USE_NAIFID flag).
// See https://calceph.imcce.fr/docs/5.0.1/calceph_c.pdf
enum class CelestialBody {
  BMercury = NAIFID_MERCURY_BARYCENTER,
  BVenus = NAIFID_VENUS_BARYCENTER,
  BEarth = NAIFID_EARTH_MOON_BARYCENTER,
  BMars = NAIFID_MARS_BARYCENTER,
  BJupiter = NAIFID_JUPITER_BARYCENTER,
  BSaturn = NAIFID_SATURN_BARYCENTER,
  BUranus = NAIFID_URANUS_BARYCENTER,
  BNeptune = NAIFID_NEPTUNE_BARYCENTER,
  Sun = NAIFID_SUN,
  Moon = NAIFID_MOON,
  Mercury = NAIFID_MERCURY,
  Venus = NAIFID_VENUS,
  Earth = NAIFID_EARTH,
  Mars = NAIFID_MARS,
  Jupiter = NAIFID_JUPITER,
  Saturn = NAIFID_SATURN,
  Uranus = NAIFID_URANUS,
  Neptune = NAIFID_NEPTUNE
};

class Ephemerid {
  t_calcephbin *eph_;

public:
  Ephemerid(const std::string &path) : eph_(calceph_open(path.c_str())) {
    if (!eph_)
      
      
      
      throw std::runtime_error("file not found!");
  }

  PointBody computePointBody(const CelestialBody centre,
                             const CelestialBody target,
                             const Time<Scale::TDB> &time) const noexcept {
    Eigen::Vector<double, 6> PV;
    calceph_compute_unit(
        eph_, time.jd1(), time.jd2(), static_cast<int>(target),
        static_cast<int>(centre),
        CALCEPH_UNIT_KM + CALCEPH_UNIT_SEC + CALCEPH_USE_NAIFID, PV.data());
    PV *= 1000;
    return {{PV.head<3>()}, PV.tail<3>()};
  }

  double constant(const char *name) const noexcept {
    double v = 0;
    if (!calceph_getconstant(eph_, name, &v))
      return 0;
    return v;
  }

  ~Ephemerid() {
           calceph_close(eph_);
  }
};

#endif
