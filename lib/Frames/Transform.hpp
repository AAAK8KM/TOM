#ifndef frames_transform_hpp__
#define frames_transform_hpp__

#include "Parameters.hpp"
#include <Eigen/Core>
#include <Eigen/Geometry>
#include <cstddef>
#include <tuple>

class Transform {
  Eigen::Vector3d Dr;
  Eigen::Vector3d w;
  Eigen::Vector3d v;
  Eigen::Matrix3d Q;

  template <std::size_t SP, class... Ps>
  SYSP<SP> convert(const std::tuple<Ps...> &param) const {
    const auto &s = std::get<SYSP<SP>>(param);
    if constexpr (SP == ESYSP::PT) {
      return {Q * (s.p - Dr)};
    } else if constexpr (SP == ESYSP::VEL) {
      Eigen::Vector3d r = Q * (std::get<SYSP<ESYSP::PT>>(param).p - Dr);
      return {Q * (s.p - v) - w.cross(r)};
    } else if constexpr (SP == ESYSP::ROT) {
      return {Eigen::Quaterniond(Q) * s.p};
    } else if constexpr (SP == ESYSP::ANGVEL) {
      return {Q * s.p - w};
    } else { // VEC
      return {Q * s.p};
    }
  }

public:
  Transform(const Eigen::Vector3d &Dr, const Eigen::Vector3d &w,
            const Eigen::Vector3d &v, const Eigen::Matrix3d &Q)
      : Dr(Dr), w(w), v(v), Q(Q) {}

  Transform operator*(const Transform &rhs) const {
    return {Dr + Q.transpose() * rhs.Dr, rhs.w + rhs.Q * w,
            v + Q.transpose() * (rhs.v + w.cross(rhs.Dr)), rhs.Q * Q};
  }

  template <std::size_t SP> SYSP<SP> operator()(const SYSP<SP> &s) const {
    return convert<SP>(std::tuple<SYSP<SP>>(s));
  }

  template <std::size_t... SPs>
  ParamrterSet<SPs...> operator()(ParamrterSet<SPs...> ps) const {
    const auto &param = ps.getAllParametrs();
    return {convert<SPs>(param)...};
  }
};

#endif
