#ifndef frames_converter_hpp__
#define frames_converter_hpp__

#include "EOP/EOP.hpp"
#include "Frames/Transform.hpp"
#include "Time/Converter.hpp"
#include "Time/Time.hpp"
#include "VectorOperations/Filler.hpp"
#include "constants.hpp"
#include "sofa.h"
#include <Eigen/Core>
#include <Eigen/Geometry>

template <EOPC EOPT, TimeDeltaHandler D> class FrameConverter {
  EOPT &eop_;
  TimeConverter<D> &tc_;

  Eigen::Vector3d Z0 = Eigen::Vector3d::Zero();

public:
  FrameConverter(EOPT &eop, TimeConverter<D> &tc) : eop_(eop), tc_(tc) {}

  template <FRAME To, FRAME From>
  Transform getTransform(const Time<Scale::TT> &time) const;

  // Q^T -> GCRF -> CIRF
  Transform GCRF2CIRF(const Time<Scale::TT> &time) {
    double X, Y, s;
    iauXys06a(time.jd1(), time.jd2(), &X, &Y, &s);
    double qt[3][3];
    CIPP c = eop_.cipp(tc_.template convert<Scale::UTC>(time).mjd());
    s -= (X * c.dY + Y * c.dX + c.dX * c.dY) / 2;
    X += c.dX;
    Y += c.dY;
    iauC2ixys(X, Y, s, qt);
    return {Z0, Z0, Z0, d33RM2M3d(qt)};
  }

  // ROT^T -> CIRF -> TIRF
  Transform CIRF2TIRF(const Time<Scale::TT> &time) {
    const auto ut = tc_.template convert<Scale::UT1>(time);
    const double theta = iauEra00(ut.jd1(), ut.jd2());
    const Eigen::Matrix3d RzT =
        Eigen::AngleAxisd(-theta, Eigen::Vector3d::UnitZ()).toRotationMatrix();
    return {Z0, Eigen::Vector3d{0, 0, 2 * std::numbers::pi / secondsInDay}, Z0,
            RzT};
  }

  // W^T -> TIRF -> ITRF
  Transform TIRF2ITRF(const Time<Scale::TT> &time) {
    double wt[3][3];
    const double sp = iauSp00(time.jd1(), time.jd2());
    TIOP c = eop_.pole(tc_.template convert<Scale::UTC>(time).mjd());
    iauPom00(c.Xp, c.Yp, sp, wt);
    return {Z0, Z0, Z0, d33RM2M3d(wt)};
  }

  Transform GCRF2ITRF(const Time<Scale::TT> &time) {
    return GCRF2CIRF(time) * CIRF2TIRF(time) * TIRF2ITRF(time);
  }
};

#endif
