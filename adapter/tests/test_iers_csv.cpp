#include "EOP/Containers.hpp"
#include "IERSCSV.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>

namespace {
constexpr std::string_view header = "mjd,dut,Xp,Yp,dX,dY\n";
constexpr std::string_view firstRow = "61254,0.012,1e-6,2e-6,3e-9,-4e-9\n";

std::filesystem::path fixturePath(std::string_view name) {
  return std::filesystem::path(ORBMECH_IERS_TEST_DATA) / name;
}

std::string fixtureText(std::string_view name) {
  std::ifstream input(fixturePath(name));
  if (!input)
    throw std::runtime_error("cannot open CSV test fixture");
  std::ostringstream text;
  text << input.rdbuf();
  return text.str();
}

void expectDay(const DailyEOP &actual, const DailyEOP &expected) {
  EXPECT_DOUBLE_EQ(actual.mjd, expected.mjd);
  EXPECT_DOUBLE_EQ(actual.dut, expected.dut);
  EXPECT_DOUBLE_EQ(actual.Xp, expected.Xp);
  EXPECT_DOUBLE_EQ(actual.Yp, expected.Yp);
  EXPECT_DOUBLE_EQ(actual.dX, expected.dX);
  EXPECT_DOUBLE_EQ(actual.dY, expected.dY);
}

void expectData(const EOPVector &actual, const EOPVector &expected) {
  ASSERT_EQ(actual.size(), expected.size());
  for (std::size_t i = 0; i < actual.size(); ++i) {
    SCOPED_TRACE(i);
    expectDay(actual[i], expected[i]);
  }
}

EOPVector seeded(double start = 61254, std::size_t size = 3) {
  EOPVector data(start, size);
  for (std::size_t i = 0; i < size; ++i) {
    const double n = static_cast<double>(i);
    data[i] = {100 + n, 200 + n, 300 + n, 400 + n, 500 + n, 600 + n};
  }
  return data;
}

// Exercise the same contract through text and local-file entry points.
class CSVInput : public ::testing::TestWithParam<bool> {
  std::filesystem::path temporary_;

protected:
  void SetUp() override {
    if (GetParam()) {
      temporary_ = std::filesystem::temp_directory_path() /
          ("orbmech-csv-" + std::to_string(
              std::chrono::steady_clock::now().time_since_epoch().count()));
      ASSERT_TRUE(std::filesystem::create_directory(temporary_));
    }
  }
  void TearDown() override {
    if (!temporary_.empty()) {
      std::error_code error;
      std::filesystem::remove_all(temporary_, error);
    }
  }

  template <EOPcontainer C>
  iers::FillReport load(C &data, std::string_view text) {
    if (!GetParam())
      return iers::fill_from_csv(data, text);
    const auto path = temporary_ / "input.csv";
    {
      std::ofstream output(path, std::ios::binary);
      output << text;
      if (!output)
        throw std::runtime_error("cannot write CSV test input");
    }
    return iers::fill_from_csv_file(data, path);
  }
};

TEST_P(CSVInput, LoadsAllFieldsAndInterpolates) {
  EOPVector data(61254, 3);
  const auto report = load(data, fixtureText("eop-valid.csv"));
  EXPECT_EQ(report.written, 3u);
  EXPECT_EQ(report.skipped, 0u);
  EXPECT_DOUBLE_EQ(report.firstMjd, 61254);
  EXPECT_DOUBLE_EQ(report.lastMjd, 61256);
  for (std::size_t i = 0; i < data.size(); ++i) {
    const double n = static_cast<double>(i);
    expectDay(data[i], {61254 + n, 0.012 + n * 0.002,
                       (1 + n) * 1e-6, (2 + 2 * n) * 1e-6,
                       (3 + 2 * n) * 1e-9, (-4 - 2 * n) * 1e-9});
  }
  const EOP<EOPVector> eop(data);
  EXPECT_DOUBLE_EQ(eop.dut(61254.5), 0.013);
  EXPECT_DOUBLE_EQ(eop.pole(61254.5).Xp, 1.5e-6);
  EXPECT_DOUBLE_EQ(eop.pole(61254.5).Yp, 3e-6);
  EXPECT_DOUBLE_EQ(eop.cipp(61254.5).dX, 4e-9);
  EXPECT_DOUBLE_EQ(eop.cipp(61254.5).dY, -5e-9);
}

TEST_P(CSVInput, SupportsReorderedQuotedColumnsWhitespaceAndCrLf) {
  EOPArray<1> data(61254);
  load(data, "\r\n \"dY\", dX, Yp, Xp, dut, mjd \r\n"
             "\"-4e-9\",3e-9,2e-6,1e-6,0.012,61254\r\n");
  expectDay(data[0], {61254, 0.012, 1e-6, 2e-6, 3e-9, -4e-9});
}

TEST_P(CSVInput, FillsOnlyTheWindowAndPreservesUncoveredSlots) {
  const auto text = fixtureText("eop-valid.csv");
  EOPArray<1> small(61255);
  const auto report = load(small, text);
  EXPECT_EQ(report.written, 1u);
  EXPECT_EQ(report.skipped, 2u);
  EXPECT_DOUBLE_EQ(report.firstMjd, 61254);
  EXPECT_DOUBLE_EQ(report.lastMjd, 61256);
  expectDay(small[0], {61255, 0.014, 2e-6, 4e-6, 5e-9, -6e-9});
  auto wide = seeded(61253, 5);
  const auto before = wide;
  load(wide, text);
  expectDay(wide[0], before[0]);
  expectDay(wide[4], before[4]);
}

TEST_P(CSVInput, RejectsMalformedRowsWithoutChangingAnyField) {
  const std::string badRows[] = {
      "61255,0.014,1,2,3\n", "61255,,1,2,3,4\n",
      "61255,nan,1,2,3,4\n", "61255,inf,1,2,3,4\n",
      "nan,0.014,1,2,3,4\n", "inf,0.014,1,2,3,4\n",
      "61255,0.014,nan,2,3,4\n", "61255,0.014,1,inf,3,4\n",
      "61255,0.014,1,2,-inf,4\n", "61255,0.014,1,2,3,nan\n",
      "61255,0.014junk,1,2,3,4\n", "61255.5,0.014,1,2,3,4\n",
      "61256,0.014,1,2,3,4\n", "61254,0.014,1,2,3,4\n",
      "61253,0.014,1,2,3,4\n", "61255,\"0.014,1,2,3,4\n"};
  for (const auto &row : badRows) {
    SCOPED_TRACE(row);
    auto data = seeded();
    const auto before = data;
    EXPECT_THROW(load(data, std::string(header) + std::string(firstRow) + row),
                 iers::ParseError);
    expectData(data, before);
  }
}

TEST_P(CSVInput, RequiresACompleteUniqueHeaderAndDailyRows) {
  const std::string_view bad[] = {
      "", "mjd,dut,Xp,Yp,dX,dY\n", "mjd,dut,Xp,Yp,dX,dX\n1,2,3,4,5,6",
      "mjd,dut,X,Y,dX,dY\n1,2,3,4,5,6",
      "61254,0.012,1e-6,2e-6,3e-9,-4e-9\n",
      "mjd,dut,Xp,Yp,dX,dY,extra\n1,2,3,4,5,6,7"};
  for (const auto text : bad) {
    SCOPED_TRACE(text);
    auto data = seeded();
    const auto before = data;
    EXPECT_THROW(load(data, text), iers::ParseError);
    expectData(data, before);
  }
}

TEST_P(CSVInput, RejectsInvalidOrUncoveredWindowsWithoutChangingData) {
  const double starts[] = {61254.5, std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity(),
                           -std::numeric_limits<double>::infinity(), 61000};
  const auto text = fixtureText("eop-valid.csv");
  for (const double start : starts) {
    SCOPED_TRACE(start);
    auto data = seeded(start);
    const auto before = data;
    EXPECT_THROW(load(data, text), iers::ParseError);
    expectData(data, before);
  }
  EOPVector empty(61254, 0);
  EXPECT_THROW(load(empty, text), iers::ParseError);
}

INSTANTIATE_TEST_SUITE_P(TextAndFile, CSVInput, ::testing::Values(false, true),
    [](const ::testing::TestParamInfo<bool> &caseInfo) {
      return caseInfo.param ? "File" : "Text";
    });

TEST(IERSCSV, CheckedInFixturesHaveIdenticalTextAndFileBehavior) {
  auto fromText = seeded();
  auto fromFile = seeded();
  const auto textReport = iers::fill_from_csv(fromText, fixtureText("eop-valid.csv"));
  const auto fileReport = iers::fill_from_csv_file(fromFile, fixturePath("eop-valid.csv"));
  expectData(fromText, fromFile);
  EXPECT_EQ(textReport.written, fileReport.written);
  EXPECT_EQ(textReport.skipped, fileReport.skipped);
  EXPECT_DOUBLE_EQ(textReport.firstMjd, fileReport.firstMjd);
  EXPECT_DOUBLE_EQ(textReport.lastMjd, fileReport.lastMjd);

  const auto before = fromText;
  EXPECT_THROW(iers::fill_from_csv(fromText, fixtureText("eop-gap.csv")), iers::ParseError);
  EXPECT_THROW(iers::fill_from_csv_file(fromFile, fixturePath("eop-gap.csv")), iers::ParseError);
  expectData(fromText, before);
  expectData(fromFile, before);
}

TEST(IERSCSV, MissingFileLeavesDataUnchanged) {
  auto data = seeded();
  const auto before = data;
  EXPECT_THROW(iers::fill_from_csv_file(data, fixturePath("missing.csv")),
               iers::ParseError);
  expectData(data, before);
}
} // namespace
