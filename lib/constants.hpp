#ifndef constants_hpp__
#define constants_hpp__

#include <numbers>
#include <type_traits>

using ull = unsigned long long;

enum class Scale { TT, TAI, UTC, UT1, TCG, TDB, TCB };

enum class FRAME { BCRF, GCRF, ITRF };

namespace ESYSP {
inline constexpr std::integral_constant<std::size_t, 1> PT{};
inline constexpr std::integral_constant<std::size_t, 2> VEC{};
inline constexpr std::integral_constant<std::size_t, 3> VEL{};
inline constexpr std::integral_constant<std::size_t, 4> ROT{};
inline constexpr std::integral_constant<std::size_t, 5> ANGVEL{};
} // namespace ESYSP

static constexpr double secondsInDay = 24 * 60 * 60;

static constexpr double mjdZero = 2400000.5;

static constexpr double deg = std::numbers::pi / 180;

static constexpr double as = deg / 3600;

static constexpr double R_earth = 6371e3;

#endif
