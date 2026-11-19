#ifndef adapter_ierscsv_hpp__
#define adapter_ierscsv_hpp__

#include "IERSBulletinB.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace iers {
namespace detail {

// This numeric CSV dialect permits whitespace and quoted fields, but no
// embedded commas, quotes, or newlines in a field.
inline std::vector<std::string_view> csv_fields(std::string_view line) {
  std::vector<std::string_view> fields;
  std::size_t pos = 0;
  while (true) {
    const auto comma = line.find(',', pos);
    auto field = trim(line.substr(pos, comma == std::string_view::npos
                                          ? comma : comma - pos));
    if (field.size() >= 2 && field.front() == '"' && field.back() == '"')
      field = field.substr(1, field.size() - 2);
    if (field.find('"') != std::string_view::npos)
      throw ParseError("CSV: invalid quoted field");
    fields.push_back(field);
    if (comma == std::string_view::npos)
      return fields;
    pos = comma + 1;
  }
}

inline std::vector<DailyEOP> csv_rows(std::string_view text) {
  constexpr std::array<std::string_view, 6> names = {
      "mjd", "dut", "Xp", "Yp", "dX", "dY"};
  std::array<std::size_t, 6> columns{};
  std::vector<DailyEOP> rows;
  bool header = false;
  std::size_t pos = 0;
  while (pos <= text.size()) {
    const auto nl = text.find('\n', pos);
    const auto line = trim(text.substr(pos, nl == std::string_view::npos
                                               ? nl : nl - pos));
    if (!line.empty()) {
      const auto fields = csv_fields(line);
      if (fields.size() != names.size())
        throw ParseError("CSV: expected six columns: mjd,dut,Xp,Yp,dX,dY");
      if (!header) {
        for (std::size_t i = 0; i < names.size(); ++i) {
          std::size_t matches = 0;
          for (std::size_t j = 0; j < fields.size(); ++j)
            if (fields[j] == names[i]) {
              columns[i] = j;
              ++matches;
            }
          if (matches != 1)
            throw ParseError("CSV: missing or duplicate column " +
                             std::string(names[i]));
        }
        header = true;
      } else {
        std::array<double, 6> values{};
        for (std::size_t i = 0; i < values.size(); ++i)
          if (!to_double(fields[columns[i]], values[i]))
            throw ParseError("CSV: invalid value in column " +
                             std::string(names[i]));
        rows.push_back({values[0], values[1], values[2], values[3],
                        values[4], values[5]});
      }
    }
    if (nl == std::string_view::npos)
      break;
    pos = nl + 1;
  }
  if (!header || rows.empty())
    throw ParseError("CSV: expected a header and daily rows");
  return rows;
}

} // namespace detail

// Read CSV text with exactly these named columns, in any order:
// mjd,dut,Xp,Yp,dX,dY. dut is in seconds; all angles are in radians.
// Samples must be consecutive whole MJD days. Blank lines are ignored.
// As with Bulletin B, only the overlap with the caller's window is filled.
// Invalid input is rejected before any slots are changed.
template <EOPcontainer C>
FillReport fill_from_csv(C &ctr, std::string_view text) {
  return detail::fill_daily_rows(ctr, detail::csv_rows(text), "CSV");
}

// Load a local CSV file with the same schema and units as fill_from_csv.
template <EOPcontainer C>
FillReport fill_from_csv_file(C &ctr, const std::filesystem::path &path) {
  std::ifstream input(path, std::ios::binary);
  if (!input)
    throw ParseError("CSV: cannot open file " + path.string());
  std::ostringstream text;
  text << input.rdbuf();
  if (input.bad() || text.bad())
    throw ParseError("CSV: cannot read file " + path.string());
  return fill_from_csv(ctr, text.str());
}

} // namespace iers

#endif
