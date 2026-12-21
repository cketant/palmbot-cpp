#include "motor_encoder_reader.h"

MotorEncoderReader::MotorEncoderReader(const pins::MotorEncoder& motorEncoder, const std::filesystem::path& chipPath) :
 motorEncsReqs_(
    gpiod::chip(chipPath)
      .prepare_request()
      .set_consumer("get-encoder-line-values")
      .add_line_settings(
        {motorEncoder.enc1, motorEncoder.enc2},
        gpiod::line_settings()
          .set_direction(gpiod::line::direction::INPUT)
          .set_edge_detection(gpiod::line::edge::BOTH)
          .set_bias(gpiod::line::bias::PULL_UP)
      )
      .do_request()
  ), motorEncoder_(motorEncoder),
  encA_(motorEncoder.enc1) {
    // Start from the real line levels so the first edge decodes against the right state
    encState_ = Quadrature::state(
      motorEncsReqs_.get_value(motorEncoder.enc1) == gpiod::line::value::ACTIVE,
      motorEncsReqs_.get_value(motorEncoder.enc2) == gpiod::line::value::ACTIVE);
  };

  std::int64_t MotorEncoderReader::readEncoderTicksBlocking(std::chrono::nanoseconds ns) {
    if (!motorEncsReqs_.wait_edge_events(ns)) return 0;

    // Both lines share one request, so the kernel hands their events over in order
    std::int64_t ticks = 0;
    const std::size_t count = motorEncsReqs_.read_edge_events(edgeEventBuffer_);
    for (std::size_t i = 0; i < count; i++) {
      const gpiod::edge_event& event = edgeEventBuffer_.get_event(i);
      const bool high = event.type() == gpiod::edge_event::event_type::RISING_EDGE;
      const bool isA = event.line_offset() == encA_;

      const std::uint8_t next = Quadrature::state(
        isA ? high : (encState_ & 0b10) != 0,
        isA ? (encState_ & 0b01) != 0 : high);
      ticks += Quadrature::step(encState_, next);
      encState_ = next;
    }
    return ticks;
  }