#ifndef frames_transform_hpp__
#define frames_transform_hpp__

#include "Parameters.hpp"
#include <Eigen/Core>
#include <Eigen/Geometry>
#include <cstddef>
#include <tuple>

class Transform {
  Eigen::Vector3d Dr_;
  Eigen::Vector3d w_;
  Eigen::Vector3d v_;
  Eigen::Matrix3d Q_;

  template <std::size_t SP, class... Ps>
  SYSP<SP> convert(const std::tuple<Ps...> &param) const {
    const auto &s = std::get<SYSP<SP>>(param);
    if constexpr (SP == ESYSP::PT) {
      return {Q_ * (s.p - Dr_)};
    } else if constexpr (SP == ESYSP::VEL) {
      Eigen::Vector3d r = Q_ * (std::get<SYSP<ESYSP::PT>>(param).p - Dr_);
      return {Q_ * (s.p - v_) - w_.cross(r)};
    } else if constexpr (SP == ESYSP::ROT) {
      return {Eigen::Quaterniond(Q_) * s.p};
    } else if constexpr (SP == ESYSP::ANGVEL) {
      return {Q_ * s.p - w_};
    } else { // VEC
      return {Q_ * s.p};
    }
  }

public:
  Transform(const Eigen::Vector3d &Dr, const Eigen::Vector3d &w,
            const Eigen::Vector3d &v, const Eigen::Matrix3d &Q)
      : Dr_(Dr), w_(w), v_(v), Q_(Q) {}

  Transform operator*(const Transform &rhs) const {
    return {Dr_ + Q_.transpose() * rhs.Dr_, rhs.w_ + rhs.Q_ * w_,
            v_ + Q_.transpose() * (rhs.v_ + w_.cross(rhs.Dr_)), rhs.Q_ * Q_};
  }

  template <std::size_t SP> SYSP<SP> operator()(const SYSP<SP> &s) const {
    return convert<SP>(std::tuple<SYSP<SP>>(s));
  }

  template <std::size_t... SPs>
  ParamrterSet<SPs...> operator()(ParamrterSet<SPs...> ps) const {
    const auto &param = ps.getAllParametrs();
    return {convert<SPs>(param)...};
  }

  Eigen::Matrix3d getQ() { return Q_; }
};

#endif
