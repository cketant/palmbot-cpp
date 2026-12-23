#include "system_identification/stopping_distance.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "lib/shutdown.h"
#include "system_identification/measurement_utils.h"

namespace SystemIdentification {

void stoppingDistance(MotorPCA9685& motors, DRV8833& drv8833) {
  constexpr std::array<float, 3> duties {0.4f, 0.7f, 1.0f};
  constexpr auto drive = std::chrono::milliseconds(800);
  constexpr auto maxStop = std::chrono::milliseconds(2000);
  constexpr auto stillFor = 0.2;            // seconds with no ticks counts as stopped
  constexpr auto period = std::chrono::milliseconds(5);
  constexpr auto rest = std::chrono::milliseconds(1000);

  std::filesystem::path path;
  std::ofstream csv = openMeasurementCsv("stopping_distance",
      "duty,direction,mode,left_ticks_per_s_before,right_ticks_per_s_before,"
      "left_mm_per_s_before,right_mm_per_s_before,left_stop_ticks,right_stop_ticks,"
      "left_stop_mm,right_stop_mm,left_stop_ms,right_stop_ms", path);

  // Time of the last tick on one wheel, relative to the stop command
  auto lastTickTime = [](const std::vector<TickSample>& s, bool left) {
    double t = 0;
    for (std::size_t i = 1; i < s.size(); i++) {
      const auto a = left ? s[i - 1].left : s[i - 1].right;
      const auto b = left ? s[i].left : s[i].right;
      if (a != b) t = s[i].t;
    }
    return t;
  };

  int sign = +1;
  for (const char* mode : {"coast", "brake"}) {
    for (float duty : duties) {
      for (int run = 0; run < 2 && !Shutdown::requested(); run++, sign = -sign) {
        motors.coast();
        Shutdown::sleepFor(rest);

        // Drive until steady; the speed before the stop is the last 100 ms
        std::vector<TickSample> driving;
        std::int64_t l = 0, r = 0;
        const auto tStart = std::chrono::steady_clock::now();
        motors.setWheelDuty(motors.LEFT, sign * duty);
        motors.setWheelDuty(motors.RIGHT, sign * duty);
        recordTicks(drv8833, tStart, drive, period, l, r, driving);
        if (driving.empty()) break;
        const auto [lv, rv] = trailingRate(driving, driving.size() - 1, 0.1);

        // Stop, then record until both wheels have been still for stillFor
        if (std::string(mode) == "coast") motors.coast(); else motors.brake();
        std::vector<TickSample> stopping;
        l = 0; r = 0;
        const auto tStop = std::chrono::steady_clock::now();
        const auto deadline = tStop + maxStop;
        while (std::chrono::steady_clock::now() < deadline && !Shutdown::requested()) {
          recordTicks(drv8833, tStop, std::chrono::milliseconds(50), period, l, r, stopping);
          const double tNow = std::chrono::duration<double>(std::chrono::steady_clock::now() - tStop).count();
          if (tNow - std::max(lastTickTime(stopping, true), lastTickTime(stopping, false)) >= stillFor) break;
        }
        motors.coast();

        const char* direction = sign > 0 ? "forward" : "reverse";
        char row[256];
        std::snprintf(row, sizeof(row), "%.2f,%s,%s,%.0f,%.0f,%.0f,%.0f,%lld,%lld,%.1f,%.1f,%.0f,%.0f\n",
                      duty, direction, mode, lv, rv, lv * kMmPerTick, rv * kMmPerTick,
                      static_cast<long long>(l), static_cast<long long>(r), l * kMmPerTick, r * kMmPerTick,
                      lastTickTime(stopping, true) * 1000.0, lastTickTime(stopping, false) * 1000.0);
        csv << row << std::flush;
        std::printf("  %-5s duty %.2f %-7s: stopped in %.1f / %.1f mm\n", mode, duty, direction,
                    l * kMmPerTick, r * kMmPerTick);
      }
    }
  }
  motors.coast();
  std::printf("Done: %s\n", path.c_str());
}

}  // namespace SystemIdentification
