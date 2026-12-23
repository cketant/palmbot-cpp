#include "system_identification/duty_speed_sweep.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "lib/shutdown.h"
#include "system_identification/measurement_utils.h"

namespace SystemIdentification {

void dutySpeedSweep(MotorPCA9685& motors, DRV8833& drv8833, I2CBus& bus) {
  constexpr float dutyStep = 0.05f;
  constexpr int steps = 20;                              // 0.05 .. 1.00
  constexpr auto rest = std::chrono::milliseconds(1500);  // before each sweep
  constexpr auto settle = std::chrono::milliseconds(500); // after each duty change
  constexpr auto window = std::chrono::milliseconds(100);
  constexpr int windows = 10;
  constexpr auto poll = std::chrono::milliseconds(5);

  // Ticks on one wheel over `span`; also drains events left from before it starts
  auto ticksOver = [&](bool left, std::chrono::nanoseconds span) {
    std::int64_t ticks = 0;
    const auto end = std::chrono::steady_clock::now() + span;
    while (std::chrono::steady_clock::now() < end && !Shutdown::requested()) {
      const std::int64_t l = drv8833.readLeftMotorEncoderTicks(poll);
      const std::int64_t r = drv8833.readRightMotorEncoderTicks(poll);
      ticks += left ? l : r;
    }
    return ticks;
  };

  std::filesystem::path path;
  std::ofstream csv = openMeasurementCsv("duty_speed",
      "wheel,direction,sweep,duty,ticks_per_s,ticks_per_s_std,ticks_per_s_min,"
      "ticks_per_s_max,wheel_rpm,battery_v,elapsed_s", path);

  const auto t0 = std::chrono::steady_clock::now();
  struct Run { const char* wheel; const MotorPCA9685::Wheel& w; bool left; };
  const std::array<Run, 2> runs {{{"left", motors.LEFT, true}, {"right", motors.RIGHT, false}}};

  for (const Run& run : runs) {
    for (int sign : {+1, -1}) {
      const char* direction = sign > 0 ? "forward" : "reverse";
      motors.coast();
      ticksOver(run.left, rest);
      std::printf("%s %s\n", run.wheel, direction);

      for (const char* sweep : {"up", "down"}) {
        for (int i = 0; i < steps && !Shutdown::requested(); i++) {
          const int k = std::string(sweep) == "up" ? i + 1 : steps - i;
          const float duty = k * dutyStep;
          motors.setWheelDuty(run.w, sign * duty);
          ticksOver(run.left, settle);

          std::vector<double> rates;
          for (int n = 0; n < windows && !Shutdown::requested(); n++) {
            rates.push_back(ticksOver(run.left, window) / std::chrono::duration<double>(window).count());
          }
          if (rates.empty()) break;
          double mean = 0, var = 0;
          for (double r : rates) mean += r;
          mean /= rates.size();
          for (double r : rates) var += (r - mean) * (r - mean);
          const double stdev = std::sqrt(var / rates.size());
          const auto [lo, hi] = std::minmax_element(rates.begin(), rates.end());

          const double volts = batteryVolts(bus);
          const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
          char row[256];
          std::snprintf(row, sizeof(row), "%s,%s,%s,%.2f,%.1f,%.1f,%.1f,%.1f,%.2f,%s,%.1f\n",
                        run.wheel, direction, sweep, duty, mean, stdev, *lo, *hi,
                        mean * 60.0 / kCountsPerWheelRev,
                        std::isnan(volts) ? "" : std::to_string(volts).substr(0, 5).c_str(), elapsed);
          csv << row << std::flush;
          std::printf("  %-4s duty %.2f  %8.1f ticks/s  (std %.1f)\n", sweep, duty, mean, stdev);
        }
      }
    }
  }
  motors.coast();
  std::printf("Done: %s\n", path.c_str());
}

}  // namespace SystemIdentification
