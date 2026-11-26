#pragma once

#include "Physics/GOST4401_81Raw.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>

#include <math.h>

template <typename T>
concept AtmosphereModel = requires(const T &t, double height) {
  { t.rho(height) } -> std::convertible_to<double>;
};

class Gost4401StaticAtmosphere {

public:
  static double rho(double height) {

    if (height >= GOST4401_81Raw::maxHeight)
      return 0;
    if (height < GOST4401_81Raw::minHeight)
      return GOST4401_81Raw::density[0];

    const auto r = std::upper_bound(GOST4401_81Raw::height.begin(),
                                    GOST4401_81Raw::height.end(), height);

    const std::size_t idx = static_cast<std::size_t>(
        std::distance(GOST4401_81Raw::height.begin(), r));

    const auto &ah = GOST4401_81Raw::height;

    return std::lerp(GOST4401_81Raw::density[idx],
                     GOST4401_81Raw::density[idx + 1],
                     (height - ah[idx]) / (ah[idx + 1] - ah[idx]));
  }
};
