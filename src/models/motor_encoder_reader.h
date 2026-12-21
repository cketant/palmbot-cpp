#pragma once

#include <gpiod.hpp>
#include <filesystem>
#include <chrono>

#include "config/pins.h"
#include "lib/quadrature.h"

class MotorEncoderReader {

  public:
    MotorEncoderReader(const pins::MotorEncoder& motorEncoder, const std::filesystem::path& chipPath);

    /**
     * Wait up to the timeout for encoder edges and decode them as quadrature (x4)
     * @param - ns Timeout for waiting for ticks in nanoseconds
     * @return - Signed ticks since the last call: positive when enc1 (A) leads enc2 (B),
     *           negative in the other direction, 0 on timeout
     */
    std::int64_t readEncoderTicksBlocking(std::chrono::nanoseconds ns);

  private:
    /**
     * Motor Encoder pin line requests to read 
     */
    gpiod::line_request motorEncsReqs_;
    /**
     * Encoder pin values
     */
    const pins::MotorEncoder& motorEncoder_;
    /**
     * Counting ticks of the encoders. Call this blocks 
     */
    gpiod::edge_event_buffer edgeEventBuffer_ {1024};
    /**
     * Encoder A line offset, copied so decoding doesn't depend on motor_ outliving us
     */
    const pins::Gpio encA_;
    /**
     * Last decoded quadrature state, (A << 1) | B
     */
    std::uint8_t encState_ = 0;

};