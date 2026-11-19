#ifndef vectoroperations_filler_hpp__
#define vectoroperations_filler_hpp__

#include <Eigen/Core>

inline Eigen::Matrix3d d33RM2M3d(const double m[3][3]) {
  Eigen::Matrix3d M;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      M(i, j) = m[i][j];
  return M;
}

#endif
