#ifndef physics_forces_hpp__
#define physics_forces_hpp__

#include "Ephemerid.hpp"
#include "Frames/Frames.hpp"
#include "Mu.hpp"
#include "Time/Time.hpp"
#include "constants.hpp"

#include <Eigen/Core>

#include <cmath>
#include <concepts>
#include <functional>
#include <tuple>
#include <vector>

class Force {
public:
  virtual Eigen::Vector3d operator()() const = 0;
};

template <class T>
concept ForceType = std::derived_from<T, Force>;

template <ForceType... Fs>
  requires(sizeof...(Fs) > 0)
class ForceAccumulator : public Force {
  std::tuple<Fs...> forces_;

public:
  ForceAccumulator(const Fs &...forces) : forces_(forces...) {}

  Eigen::Vector3d operator()() const {

    return std::apply([&](const auto &...t) { return (t() + ...).eval(); },
                      forces_);
  }
};

class ThirdBodyForce : public Force {

  const Ephemerid &eph_;
  const CelestialBody centre_;
  const std::vector<CelestialBody> bodies_;

  // captured parametres
  const Point &p_;
  const Time<Scale::TT> &time_;
  const std::function<Time<Scale::TDB>(const Time<Scale::TT> &)> cnv_;

public:
  ThirdBodyForce(
      const Ephemerid &ephemerid, const std::vector<CelestialBody> &bodies,
      const CelestialBody &centre, const Point &p, const Time<Scale::TT> &time,
      const std::function<Time<Scale::TDB>(const Time<Scale::TT> &)> &cnv)
      : eph_(ephemerid), centre_(centre), bodies_(bodies), p_(p), time_(time),
        cnv_(cnv) {}

  Eigen::Vector3d operator()() const {
    Eigen::Vector3d sum = Eigen::Vector3d::Zero();
    for (const auto b : bodies_) {
      const Eigen::Vector3d r_b =
          eph_.computePointBody(centre_, b, cnv_(time_)).r;
      const Eigen::Vector3d r_cb = r_b - p_.r;
      const Eigen::Vector3d acceleration =
          mu(eph_, b) *
          (r_cb / std::pow(r_cb.norm(), 3) - r_b / std::pow(r_b.norm(), 3));
      sum += acceleration;
    }
    return sum;
  }
};

#endif
