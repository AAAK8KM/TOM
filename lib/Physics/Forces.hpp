#ifndef physics_forces_hpp__
#define physics_forces_hpp__

#include "Ephemerid.hpp"
#include "Frames/Parameters.hpp"
#include "Mu.hpp"
#include "Time/Time.hpp"
#include "constants.hpp"

#include <Eigen/Core>
#include <GeographicLib/GravityModel.hpp>

#include <cmath>
#include <concepts>
#include <functional>
#include <tuple>
#include <vector>

class Acceleration {
public:
  virtual Eigen::Vector3d operator()() const = 0;
};

template <class T>
concept AccelerationType = std::derived_from<T, Acceleration>;

template <Scale Sc, typename Params, AccelerationType... Fs>
  requires(sizeof...(Fs) > 0)
class AccelerationAccumulator : public Acceleration {
  std::tuple<Fs...> forces_;

public:
  AccelerationAccumulator(const Fs &...forces) : forces_(forces...) {}

  Eigen::Vector3d operator()(const Time<Sc> &time, const Eigen::Vector3d &r,
                             const Params &p) const {

    return std::apply(
        [&](const auto &...t) { return (t(time, r, p) + ...).eval(); },
        forces_);
  }
};

template <Scale Sc, typename Params>
class ThirdBodyAcceleration : public Acceleration {

  const Ephemerid &eph_;
  const CelestialBody centre_ = CelestialBody::Earth;
  const std::vector<CelestialBody> bodies_;

  // captured parametres
  const std::function<Time<Scale::TDB>(const Time<Sc> &)> cnv_;

public:
  ThirdBodyAcceleration(
      const Ephemerid &ephemerid, const std::vector<CelestialBody> &bodies,
      const std::function<Time<Scale::TDB>(const Time<Sc> &)> &cnv)
      : eph_(ephemerid), bodies_(bodies), cnv_(cnv) {}

  Eigen::Vector3d operator()(const Time<Sc> &time, const Eigen::Vector3d &r,
                             const Params &) const {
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

template <Scale Sc, typename Params>
class ManiBodeyGravityAcceleration : public Acceleration {
  GeographicLib::GravityModel gm_;

public:
  ManiBodeyGravityAcceleration(const std::string &model,
                               const std::string &path, int maxN = -1,
                               int maxM = -1)
      : gm_(model, path, maxN, maxM) {};

  Eigen::Vector3d operator()(const Time<Sc> &, const Eigen::Vector3d &r,
                             const Params &) const {
    double gx, gy, gz;
    gm_.V(r.x(), r.y(), r.z(), gx, gy, gz);
    return {gx, gy, gz};
  }
};

#endif
