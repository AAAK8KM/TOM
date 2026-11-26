#include "Physics/Forces.hpp"
#include "Physics/atmosphere.hpp"
#include "Time/Time.hpp"
#include "constants.hpp"
#include <Eigen/Core>
#include <iostream>

struct SimP {
  Eigen::Vector3d v;
  double Cbal;
};

int main() {

  SimP p = {{1, 0, -1}, 5};
  Eigen::Vector3d r = {R_earth + 100e3, 0, 0};
  Time<Scale::TT> time(0, 0);

  Gost4401StaticAtmosphere gsa;

  auto am = DragAcceleration<SimP, Gost4401StaticAtmosphere>(gsa);

  std::cout << am(time, r, p) << std::endl;
  return 0;
}
