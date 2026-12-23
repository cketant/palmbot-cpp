#include "system_identification/step_response.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>

#include "lib/shutdown.h"
#include "system_identification/measurement_utils.h"

namespace SystemIdentification {

void stepResponse(MotorPCA9685& motors, DRV8833& drv8833) {
  enum class Kind { Duty, Coast, Brake };
  struct State { Kind kind; float duty; const char* label; };
  struct Step { State from; State to; };
  const State coast{Kind::Coast, 0, "coast"}, brake{Kind::Brake, 0, "brake"};
  const State fwd04{Kind::Duty, 0.4f, "0.40"}, fwd08{Kind::Duty, 0.8f, "0.80"};
  const State fwd10{Kind::Duty, 1.0f, "1.00"}, rev04{Kind::Duty, -0.4f, "-0.40"};
  const std::array<Step, 8> steps {{
    {coast, fwd04},   // start from rest
    {fwd04, fwd08},   // speed up
    {fwd08, fwd04},   // slow down
    {fwd04, coast},   // spin down, coasting
    {coast, fwd10},   // full-duty start
    {fwd10, coast},   // spin down from full, coasting
    {fwd10, brake},   // spin down from full, braked
    {coast, rev04},   // start from rest in reverse
  }};
  constexpr int repeats = 3;
  constexpr auto settle = std::chrono::milliseconds(1200);
  constexpr auto pre = std::chrono::milliseconds(100);
  constexpr auto post = std::chrono::milliseconds(1000);
  constexpr auto period = std::chrono::milliseconds(5);
  constexpr double rateSpan = 0.020;

  auto apply = [&](const State& st) {
    if (st.kind == Kind::Coast) motors.coast();
    else if (st.kind == Kind::Brake) motors.brake();
    else { motors.setWheelDuty(motors.LEFT, st.duty); motors.setWheelDuty(motors.RIGHT, st.duty); }
  };

  std::filesystem::path path;
  std::ofstream csv = openMeasurementCsv("step_response",
      "step,repeat,from,to,t_ms,left_ticks,right_ticks,left_ticks_per_s,right_ticks_per_s", path);

  for (std::size_t n = 0; n < steps.size() && !Shutdown::requested(); n++) {
    const Step& step = steps[n];
    std::printf("step %zu: %s -> %s\n", n + 1, step.from.label, step.to.label);
    for (int rep = 1; rep <= repeats && !Shutdown::requested(); rep++) {
      // Settle in the "from" state, draining encoder events
      apply(step.from);
      std::vector<TickSample> ignored;
      std::int64_t l = 0, r = 0;
      recordTicks(drv8833, std::chrono::steady_clock::now(), settle, period, l, r, ignored);

      // 100 ms before the change, then the change at t = 0, then 1 s after
      std::vector<TickSample> samples;
      l = 0; r = 0;
      const auto tChange = std::chrono::steady_clock::now() + pre;
      recordTicks(drv8833, tChange, pre, period, l, r, samples);
      apply(step.to);
      recordTicks(drv8833, tChange, post, period, l, r, samples);

      for (std::size_t i = 0; i < samples.size(); i++) {
        const auto [lr, rr] = trailingRate(samples, i, rateSpan);
        char row[160];
        std::snprintf(row, sizeof(row), "%zu,%d,%s,%s,%.1f,%lld,%lld,%.0f,%.0f\n", n + 1, rep,
                      step.from.label, step.to.label, samples[i].t * 1000.0,
                      static_cast<long long>(samples[i].left), static_cast<long long>(samples[i].right), lr, rr);
        csv << row;
      }
      csv << std::flush;
    }
  }
  motors.coast();
  std::printf("Done: %s\n", path.c_str());
}

}  // namespace SystemIdentification
