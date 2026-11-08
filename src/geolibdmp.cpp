#include "iomanip"
#include <Eigen/Core>
#include <GeographicLib/GravityModel.hpp>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <ios>

int main() {
  const auto path =
      std::filesystem::path(__FILE__).parent_path().parent_path() / "rawdata";
  Eigen::Vector3d r = {6371e3 + 100e3, 100e3, 100e3}, g1, g2;
  std::fstream res("out.csv", std::ios_base::out);
  res << "i,gx,gy,gz\n";
  for (int i = 0; i < 128; i++) {
    GeographicLib::GravityModel gm("egm2008", path.string(), i, i);
    gm.V(r.x(), r.y(), r.z(), g1.x(), g1.y(), g1.z());
    res << i << ',' << std::setprecision(16) << g1.x() << ','
        << std::setprecision(16) << g1.y() << ',' << std::setprecision(16)
        << g1.z() << '\n';
  }
  res.close();
}
