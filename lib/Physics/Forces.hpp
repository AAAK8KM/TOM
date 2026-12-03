#ifndef physics_forces_hpp__
#define physics_forces_hpp__

#include "Ephemerid.hpp"
#include "Frames/Parameters.hpp"
#include "Frames/Transform.hpp"
#include "Mu.hpp"
#include "Physics/atmosphere.hpp"
#include "SOLAR-cf.hpp"
#include "Time/Time.hpp"
#include "constants.hpp"

#include <Eigen/Core>
#include <GeographicLib/GravityModel.hpp>

#include <cmath>
#include <concepts>
#include <functional>
#include <tuple>
#include <vector>

template <typename Params> class Acceleration {
public:
  virtual Eigen::Vector3d operator()(const Time<Scale::TT> &time,
                                     const Eigen::Vector3d &r,
                                     const Params &p) const = 0;
};

template <typename P, class T>
concept AccelerationType = std::derived_from<T, Acceleration<P>>;

template <typename Params, AccelerationType<Params>... Fs>
  requires(sizeof...(Fs) > 0)
class AccelerationAccumulator : public Acceleration<Params> {
  std::tuple<Fs...> forces_;

public:
  AccelerationAccumulator(const Fs &...forces) : forces_(forces...) {}

  Eigen::Vector3d operator()(const Time<Scale::TT> &time,
                             const Eigen::Vector3d &r, const Params &p) const {

    return std::apply(
        [&](const auto &...t) { return (t(time, r, p) + ...).eval(); },
        forces_);
  }
};

template <typename Params>
class ThirdBodyAcceleration : public Acceleration<Params> {

  const Ephemerid &eph_;
  const CelestialBody centre_ = CelestialBody::Earth;
  const std::vector<CelestialBody> bodies_;

  // captured parametres
  const std::function<Time<Scale::TDB>(const Time<Scale::TT> &)> cnv_;

public:
  ThirdBodyAcceleration(
      const Ephemerid &ephemerid, const std::vector<CelestialBody> &bodies,
      const std::function<Time<Scale::TDB>(const Time<Scale::TT> &)> &cnv)
      : eph_(ephemerid), bodies_(bodies), cnv_(cnv) {}

  Eigen::Vector3d operator()(const Time<Scale::TT> &time,
                             const Eigen::Vector3d &r, const Params &) const {
    Eigen::Vector3d sum = Eigen::Vector3d::Zero();
    for (const auto b : bodies_) {
      const Eigen::Vector3d r_b =
          eph_.computePointBody(centre_, b, cnv_(time))[ESYSP::PT];
      const Eigen::Vector3d r_cb = r_b - r;
      const Eigen::Vector3d acceleration =
          mu(eph_, b) *
          (r_cb / std::pow(r_cb.norm(), 3) - r_b / std::pow(r_b.norm(), 3));
      sum += acceleration;
    }
    return sum;
  }
};

template <typename Params>
class ManiBodeyGravityAcceleration : public Acceleration<Params> {
  GeographicLib::GravityModel gm_;
  const Transform (*GCRF2TIRF)(const Time<Scale::TT> &);

public:
  ManiBodeyGravityAcceleration(const std::string &model,
                               const std::string &path, int maxN = -1,
                               int maxM = -1)
      : gm_(model, path, maxN, maxM) {};

  Eigen::Vector3d operator()(const Time<Scale::TT> &time,
                             const Eigen::Vector3d &r, const Params &) const {
    double gx, gy, gz;
    auto re = (GCRF2TIRF(time)(Point(r)))[ESYSP::PT];
    gm_.V(re.x(), re.y(), re.z(), gx, gy, gz);
    return {gx, gy, gz};
  }
};

template <typename Params, AtmosphereModel AM>
class DragAcceleration : public Acceleration<Params> {
  AM am_;

public:
  DragAcceleration(const AM &atmospheremodel) : am_(atmospheremodel) {};

  Eigen::Vector3d operator()(const Time<Scale::TT> &, const Eigen::Vector3d &r,
                             const Params &p) const {
    Eigen::Vector3d v = p.v;

    double Cbal = p.Cbal, mv = v.blueNorm();

    double rho = am_.rho(r.blueNorm() - R_earth);
    // ma = rho * V^2 * C *  S/2
    // a_vec = rho * C_bal * V * V_vec
    return (-mv * rho * Cbal * v).eval();
  }
};

template <typename Params, AtmosphereModel AM>
class SolarPressureAcceleration : public Acceleration<Params> {
  const Ephemerid &eph_;
  const CelestialBody centre_ = CelestialBody::Earth;
  const std::function<Time<Scale::TDB>(const Time<Scale::TT> &)> cnv_;

public:
  SolarPressureAcceleration(
      const Ephemerid &eph,
      const std::function<Time<Scale::TDB>(const Time<Scale::TT> &)> &cnv)
      : eph_(eph), cnv_(cnv) {};

  Eigen::Vector3d operator()(const Time<Scale::TT> &time,
                             const Eigen::Vector3d &r, const Params &p) const {

    Eigen::Vector3d r_earth = eph_.computePointBody(CelestialBody::Sun, centre_,
                                                    cnv_(time))[ESYSP::PT];
    double nu = Sun_nu(r, r_earth);

    double amp = 149597870700 / (r_earth.blueNorm());
    double I = 1361 * (amp * amp), c = 299792458;

    return p.F * nu * I / c;
  }
};

#endif
