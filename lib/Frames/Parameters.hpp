#ifndef frames_frames_hpp__
#define frames_frames_hpp__

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <constants.hpp>

template <std::size_t SP> struct SYSP; // was: template <ESYSP SP>

template <> struct SYSP<ESYSP::PT> {
  Eigen::Vector3d p;
};
template <> struct SYSP<ESYSP::VEC> {
  Eigen::Vector3d p;
};
template <> struct SYSP<ESYSP::VEL> {
  Eigen::Vector3d p;
};
template <> struct SYSP<ESYSP::ROT> {
  Eigen::Quaterniond p;
};
template <> struct SYSP<ESYSP::ANGVEL> {
  Eigen::Vector3d p;
};

template <std::size_t SP> using BPType = decltype(SYSP<SP>::p);

template <std::size_t... SPs> class ParamrterSet {
  std::tuple<SYSP<SPs>...> data_;

public:
  ParamrterSet(const BPType<SPs> &...p) : data_(p...) {}
  ParamrterSet(const SYSP<SPs> &...p) : data_(p...) {}
  ParamrterSet(std::tuple<SYSP<SPs>...> &t) : data_(t) {}

  template <std::size_t I>
  auto &operator[](std::integral_constant<std::size_t, I>) & {
    return std::get<SYSP<I>>(data_).p;
  }

  template <std::size_t I>
  const auto &operator[](std::integral_constant<std::size_t, I>) const & {
    return std::get<SYSP<I>>(data_).p;
  }

  auto &getAllParametrs() { return data_; }
};

using PointBody = ParamrterSet<ESYSP::PT, ESYSP::VEL>;
using Point = ParamrterSet<ESYSP::PT>;
#endif
