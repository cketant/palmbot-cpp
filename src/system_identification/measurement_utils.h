#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "drivers/drv8833.h"
#include "hal/i2c_bus.h"

/**
 * Shared helpers for the motor system identification tests: encoder sampling,
 * CSV output under docs/measurements, battery voltage and the wheel constants
 */
namespace SystemIdentification {

/**
 * Encoder ticks per wheel revolution. Pololu #5141: 12 counts per motor revolution
 * (x4 decoding) x 150.58:1 gearbox
 */
inline constexpr double kCountsPerWheelRev = 12.0 * 150.58;

/**
 * Wheel diameter
 */
inline constexpr double kWheelDiameterMm = 42.0;

/**
 * Distance the wheel rolls per encoder tick
 */
inline constexpr double kMmPerTick = 3.14159265358979 * kWheelDiameterMm / kCountsPerWheelRev;

/**
 * Cumulative encoder ticks on both wheels at a point in time
 */
struct TickSample {
  double t;            // seconds since the recording's reference time
  std::int64_t left;
  std::int64_t right;
};

/**
 * Poll both encoders for `span`, appending a cumulative sample about every `period`.
 * Counts continue from `left`/`right`; times are relative to `t0`
 */
void recordTicks(DRV8833& drv8833, std::chrono::steady_clock::time_point t0,
                 std::chrono::nanoseconds span, std::chrono::nanoseconds period,
                 std::int64_t& left, std::int64_t& right, std::vector<TickSample>& out);

/**
 * Speed at sample i over the trailing `span` seconds, in ticks/s
 */
std::pair<double, double> trailingRate(const std::vector<TickSample>& s, std::size_t i, double span);

/**
 * Open docs/measurements/<prefix>_YYYYMMDD-HHMMSS.csv (relative to where Main runs)
 * and write the header row
 */
std::ofstream openMeasurementCsv(const std::string& prefix, const char* header,
                                 std::filesystem::path& path);

/**
 * Battery cell voltage from the X1201 UPS fuel gauge (MAX17040 at 0x36, VCELL register 0x02:
 * a big-endian 12-bit value in the top bits, 1.25 mV per count). NaN if the read fails
 */
double batteryVolts(I2CBus& bus);

}  // namespace SystemIdentification
