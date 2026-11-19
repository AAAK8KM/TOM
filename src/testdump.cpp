#include "EOP/Containers.hpp"
#include "EOP/EOP.hpp"
#include "Frames/Convert.hpp"
#include "Frames/Transform.hpp"
#include "Time/Converter.hpp"
#include "Time/Time.hpp"
#include "Time/Transform.hpp"
#include "constants.hpp"
#include <array>
#include <iostream>

int main() {
  std::array<DailyEOP, 2> eopd = {{
      {58849.4991992591, -0.1773947, 0.075713 * as, 0.282529 * as,
       0.379e-3 * as, 0.007e-3 * as},
      {58849.4991992591, -0.1773947, 0.075713 * as, 0.282529 * as,
       0.379e-3 * as, 0.007e-3 * as},
  }};
  auto eopc = EOPArray(eopd, 58849.4991992591);
  auto eop = EOP(eopc);

  EOPTimeDelta etd(eop);
  TimeConverter tcv = TimeConverter(etd);

  FrameConverter fcv = {eop, tcv};

  Time<Scale::TT> time = {2458850, 0};

  Transform T1 = fcv.GCRF2CIRF(time), T2 = fcv.CIRF2TIRF(time),
            T3 = fcv.TIRF2ITRF(time);
  std::cout.precision(16);
  std::cout << "Q\n" << T1.getQ().transpose() << std::endl << std::endl;
  std::cout << "ROT(z)\n" << T2.getQ().transpose() << std::endl << std::endl;

  TIOP c = eop.pole(tcv.template convert<Scale::UTC>(time).mjd());

  std::cout << tcv.template convert<Scale::UT1>(time).jd1() << " "
            << tcv.template convert<Scale::UT1>(time).jd2() << "\n";
  std::cout << tcv.template convert<Scale::UTC>(time).jd2() << " " << c.Xp
            << " " << c.Yp << std::endl;

  std::cout << "W\n" << T3.getQ().transpose() << std::endl << std::endl;
}
