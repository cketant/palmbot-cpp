#include "system_identification/measurement_utils.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <stdexcept>

#include "lib/shutdown.h"

namespace SystemIdentification {

void recordTicks(DRV8833& drv8833, std::chrono::steady_clock::time_point t0,
                 std::chrono::nanoseconds span, std::chrono::nanoseconds period,
                 std::int64_t& left, std::int64_t& right, std::vector<TickSample>& out) {
  constexpr auto poll = std::chrono::milliseconds(1);
  const auto end = std::chrono::steady_clock::now() + span;
  auto next = std::chrono::steady_clock::now();
  while (!Shutdown::requested()) {
    const auto now = std::chrono::steady_clock::now();
    if (now >= next) {
      out.push_back({std::chrono::duration<double>(now - t0).count(), left, right});
      next += period;
    }
    if (now >= end) break;
    left += drv8833.readLeftMotorEncoderTicks(poll);
    right += drv8833.readRightMotorEncoderTicks(poll);
  }
}


std::pair<double, double> trailingRate(const std::vector<TickSample>& s, std::size_t i, double span) {
  std::size_t j = i;
  while (j > 0 && s[i].t - s[j].t < span) j--;
  const double dt = s[i].t - s[j].t;
  if (dt <= 0) return {0, 0};
  return {(s[i].left - s[j].left) / dt, (s[i].right - s[j].right) / dt};
}


std::ofstream openMeasurementCsv(const std::string& prefix, const char* header,
                                 std::filesystem::path& path) {
  const std::filesystem::path dir = "docs/measurements";
  std::filesystem::create_directories(dir);
  char stamp[32];
  const std::time_t now = std::time(nullptr);
  std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", std::localtime(&now));
  path = dir / (prefix + "_" + stamp + ".csv");
  std::ofstream csv(path);
  if (!csv) throw std::runtime_error("cannot open " + path.string());
  csv << header << '\n';
  std::printf("Writing %s\n", path.c_str());
  return csv;
}


double batteryVolts(I2CBus& bus) {
  std::array<std::uint8_t, 2> buf{};
  if (!bus.readReg(0x36, 0x02, buf)) return std::nan("");
  return (((buf[0] << 8) | buf[1]) >> 4) * 1.25e-3;
}

}  // namespace SystemIdentification
