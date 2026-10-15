#ifndef frames_frames_hpp__
#define frames_frames_hpp__

#include "Time/Time.hpp"
#include <Eigen/Geometry>

enum class FRAME { BCRF, GCRF, ITRF };

struct Point {
  Eigen::Vector3d r;
};

struct PointBody : Point {
  Eigen::Vector3d v;
};

struct Rotation {
  Eigen::Quaterniond q;
  Eigen::Vector3d w;
};

struct Body : PointBody, Rotation {};

#endif
