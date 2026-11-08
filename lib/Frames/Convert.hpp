#ifndef frames_converter_hpp__
#define frames_converter_hpp__

#include "EOP/EOP.hpp"
#include "Time/Converter.hpp"
#include "Time/Time.hpp"
#include "constants.hpp"
#include "sofa.h"
#include <Eigen/Core>
#include <Eigen/Geometry>

template <EOPC EOPT, TimeDeltaHandler D> class FrameConverter {
  EOPT &eop_;
  TimeConverter<D> &tc_;

  Eigen::Matrix<double, 3, 3, Eigen::RowMajor>
  getQT(const Time<Scale::TT> &time) {
    double X, Y, s;
    iauXys06a(time.jd1(), time.jd2(), &X, &Y, &s);
    Eigen::Matrix<double, 3, 3, Eigen::RowMajor> QT;
    iauC2ixys(X, Y, s, reinterpret_cast<double (*)[3]>(QT.data()));
    return QT;
  }

  Eigen::Matrix<double, 3, 3> getEROTT(const Time<Scale::TT> &time) {
    const auto ut = tc_.convert<Scale::UT1>(time);
    const double theta = iauEra00(ut.jd1(), ut.jd2());
    return Eigen::AngleAxisd(-theta, Eigen::Vector3d::UnitZ())
        .toRotationMatrix();
  }

  Eigen::Matrix<double, 3, 3, Eigen::RowMajor>
  getW(const Time<Scale::TT> &time) {
    Eigen::Matrix<double, 3, 3, Eigen::RowMajor> WT;
    const double sp = iauSp00(time.jd1(), time.jd2());
    CIPP c = eop_.pole(tc_.convert<Scale::UTC>(time).mjd());
    iauPom00(c.X, c.Y, sp, reinterpret_cast<double (*)[3]>(WT.data()));
    return WT;
  }

public:
  FrameConverter(EOPT &eop, TimeConverter<D> &tc) : eop_(eop), tc_(tc) {}
};

#endif
