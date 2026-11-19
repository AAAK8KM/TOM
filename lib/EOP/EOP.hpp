#ifndef eop_eop_hpp__
#define eop_eop_hpp__

#include <cmath>
#include <concepts>
#include <cstddef>
#include <utility>

struct DailyEOP {
  double mjd;
  double dut;
  double Xp;
  double Yp;
  double dX;
  double dY;
};

struct TIOP {
  double Xp;
  double Yp;
};

struct CIPP {
  double dX;
  double dY;
};

template <class V>
concept EOPcontainer = requires(std::size_t d, V &ctr, const V &cctr) {
  { ctr[d] } -> std::same_as<DailyEOP &>;
  { cctr[d] } -> std::same_as<const DailyEOP &>;
  { ctr.size() } -> std::same_as<std::size_t>;
  { ctr.mjd0() } -> std::same_as<double>;
};

template <EOPcontainer EOPC> class EOP {
  const EOPC &data_;

  std::pair<std::size_t, double> get_index(const double mjd) const {
    double d = std::floor(mjd - data_.mjd0());
    const double frac = mjd - data_.mjd0() - (double)d;
    return {(std::size_t)d, frac};
  };

public:
  EOP(const EOPC &data) : data_(data) {}

  // in UTC
  double dut(const double mjd) const {
    const auto [d, frac] = get_index(mjd);
    if (d + 1 >= data_.size() || mjd < data_.mjd0())
      return 0;
    const double shift =
        (data_[d + 1].dut > data_[d].dut + 0.7
             ? -1
             : (data_[d + 1].dut < data_[d].dut - 0.7 ? 1 : 0));
    return std::lerp(data_[d].dut, data_[d + 1].dut + shift, frac);
  }

  // in UTC
  TIOP pole(double mjd) const {
    const auto [d, frac] = get_index(mjd);
    if (d + 1 >= data_.size() || mjd < data_.mjd0())
      return {0, 0};
    return {std::lerp(data_[d].Xp, data_[d + 1].Xp, frac),
            std::lerp(data_[d].Yp, data_[d + 1].Yp, frac)};
  };

  // in UTC
  CIPP cipp(double mjd) const {
    const auto [d, frac] = get_index(mjd);
    if (d + 1 >= data_.size() || mjd < data_.mjd0())
      return {0, 0};
    return {std::lerp(data_[d].dX, data_[d + 1].dX, frac),
            std::lerp(data_[d].dY, data_[d + 1].dY, frac)};
  };
};

template <typename T>
concept EOPC = requires {
  []<EOPcontainer CNTR>(const EOP<CNTR> &) {}(std::declval<T>());
};

#endif
