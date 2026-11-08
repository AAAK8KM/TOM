#ifndef frames_converter_hpp__
#define frames_converter_hpp__

#include "EOP/EOP.hpp"
#include "Time/Time.hpp"
#include "constants.hpp"
#include "sofa.h"
#include <Eigen/Core>

/*
template <class T>
concept TimeDeltaHandler = requires(T delta, Time<Scale::UTC> UTC) {
  //    { delta.dut(TUTC) } -> std::same_as<double>;
  //    { delta.dut(TUT1) } -> std::same_as<double>;
  //    { delta.dttut(TTT) } -> std::same_as<double>;
  //    { delta.dttut(TUT1) } -> std::same_as<double>;
  //    { delta.dtdb(TTT) } -> std::same_as<double>;
  //    { delta.dtdb(TTDB) } -> std::same_as<double>;
};*/

template <EOPC EOPT> class FrameConverter {
  const EOPT &eop_;

  Eigen::Matrix<double, 3, 3, Eigen::RowMajor>
  getQt(const Time<Scale::TT> &time) {
    double X, Y, s;
    iauXys06a(time.jd1(), time.jd2(), &X, &Y, &s);
    Eigen::Matrix<double, 3, 3, Eigen::RowMajor> Qt;
    iauC2ixys(X, Y, s, reinterpret_cast<double (*)[3]>(Qt.data()));
    return Qt;
  }

public:
  FrameConverter(const EOPT &eop) : eop_(eop) {}
};

#endif
