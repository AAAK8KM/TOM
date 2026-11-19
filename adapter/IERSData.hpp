#ifndef adapter_iersdata_hpp__
#define adapter_iersdata_hpp__

#include "EOP/EOP.hpp"

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace iers {

class ParseError : public std::runtime_error {
public:
  explicit ParseError(const std::string &what) : std::runtime_error(what) {}
};

struct FillReport {
  std::size_t written = 0;
  std::size_t skipped = 0;
  double firstMjd = 0;
  double lastMjd = 0;
};

namespace detail {

// Validate the complete input before writing any overlapping samples. Both
// adapters use the same daily slot mapping and leave uncovered slots alone.
template <EOPcontainer C>
FillReport fill_daily_rows(C &ctr, const std::vector<DailyEOP> &rows,
                           std::string_view source) {
  const auto fail = [source](std::string_view message) {
    throw ParseError(std::string(source) + ": " + std::string(message));
  };
  // Above this range adjacent integer days cannot be represented reliably.
  const auto whole_day = [](double mjd) {
    return std::isfinite(mjd) && std::abs(mjd) < 9007199254740992.0 &&
           std::floor(mjd) == mjd;
  };
  if (rows.empty())
    fail("no daily rows");
  const double mjd0 = ctr.mjd0();
  if (!whole_day(mjd0))
    fail("container window must start on a finite whole MJD day");
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const auto &row = rows[i];
    if (!whole_day(row.mjd) || !std::isfinite(row.dut) ||
        !std::isfinite(row.Xp) || !std::isfinite(row.Yp) ||
        !std::isfinite(row.dX) || !std::isfinite(row.dY))
      fail("daily rows must have finite values and whole MJD days");
    if (i != 0 && row.mjd != rows[i - 1].mjd + 1.0)
      fail("daily series is not continuous");
  }

  FillReport report;
  report.firstMjd = rows.front().mjd;
  report.lastMjd = rows.back().mjd;
  // Check overlap before mutation, including empty container windows.
  for (const auto &row : rows) {
    const double offset = row.mjd - mjd0;
    if (offset < 0 || offset >= static_cast<double>(ctr.size()))
      ++report.skipped;
    else
      ++report.written;
  }
  if (report.written == 0)
    fail("daily rows do not overlap the container window");
  for (const auto &row : rows) {
    const double offset = row.mjd - mjd0;
    if (offset >= 0 && offset < static_cast<double>(ctr.size()))
      ctr[static_cast<std::size_t>(offset)] = row;
  }
  return report;
}

} // namespace detail
} // namespace iers

#endif
