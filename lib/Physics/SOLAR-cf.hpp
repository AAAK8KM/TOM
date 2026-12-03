#pragma once

#include <Eigen/Core>

#include <cmath>

template <std::size_t I> double a(double d) {
  static_assert(I >= 1 && I <= 8, "SOLAARS-CF coefficient index must be 1..8");

  if constexpr (I == 1) {
    return 0.1715 * std::exp(-0.1423 * d) + 0.01061 * std::exp(-0.01443 * d);
  } else if constexpr (I == 2) {
    return 0.008162 * d + 0.3401;
  } else if constexpr (I == 3) {
    return 260.9 * std::exp(-0.4661 * d) + 27.81 * std::exp(-0.009437 * d);
  } else if constexpr (I == 4) {
    return 6.385 - 0.006119 * std::pow(d, 1.176);
  } else if constexpr (I == 5) {
    return 87.56 * std::exp(-0.09188 * d) + 19.30 * std::exp(-0.01089 * d);
  } else if constexpr (I == 6) {
    return 0.002047 * d + 6.409;
  } else if constexpr (I == 7) {
    return 61.98 * std::exp(-0.1629 * d) + 27.87 * std::exp(-0.02217 * d);
  } else if constexpr (I == 8) {
    return 6.413 * std::exp(-0.0002593 * d) - 0.01479 * std::exp(-0.1318 * d);
  }
}

double Sun_nu(const Eigen::Vector3d &r, const Eigen::Vector3d &r_earth) {
  const Eigen::Vector3d axis = r_earth.normalized();
  const double along = r.dot(axis);
  if (along <= 0.0)
    return 1.0;

  const Eigen::Vector3d rho = r - along * axis;
  constexpr double k = 6378137.0 / 6356752.314245;

  const double d = along / 1e6;
  const double x =
      std::hypot(rho.norm(),
                 std::sqrt(k * k - 1.0) *
                     rho.dot(Eigen::Vector3d{0.0, -0.397777, 0.917482})) /
      //                          ^ecliptic correction
      1e6;

  const double a1 = a<1>(d);
  const double a2 = a<2>(d);
  return 0.5 + (a1 * std::tanh(a<3>(d) * (x - a<4>(d))) +
                a2 * std::tanh(a<5>(d) * (x - a<6>(d))) +
                std::tanh(a<7>(d) * (x - a<8>(d)))) /
                   (2.0 * (1.0 + a1 + a2));
}
