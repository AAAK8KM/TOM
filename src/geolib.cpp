#include "iomanip"
#include <Eigen/Core>
#include <GeographicLib/GravityModel.hpp>
#include <filesystem>
#include <iomanip>
#include <iostream>

int main() {
  const auto path =
      std::filesystem::path(__FILE__).parent_path().parent_path() / "rawdata";
  GeographicLib::GravityModel gm("egm2008", path.string());
  GeographicLib::GravityModel gm2("egm2008", path.string(), 64, 64);
  Eigen::Vector3d r = {6371e3 + 400e3, 0, 0}, g1, g2;
  gm.V(r.x(), r.y(), r.z(), g1.x(), g1.y(), g1.z());
  gm2.V(r.x(), r.y(), r.z(), g2.x(), g2.y(), g2.z());
  std::cout << std::setprecision(17) << g1.blueNorm() << '\n'
            << g2.blueNorm() << '\n';
}
