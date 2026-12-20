#include "motor_gpiod.h"

MotorGpiod::MotorGpiod(const pins::Motor& motor, const std::filesystem::path& chipPath) :
  motorInsReqs_(
    gpiod::chip(chipPath)
      .prepare_request()
      .set_consumer("set-in-line-values")
      .add_line_settings(
        {motor.in1, motor.in2},
        gpiod::line_settings().set_direction(
          gpiod::line::direction::OUTPUT
        ))
      .set_output_values({gpiod::line::value::INACTIVE, gpiod::line::value::INACTIVE })
      .do_request()
  ), motorEncsReqs_(
    gpiod::chip(chipPath)
      .prepare_request()
      .set_consumer("get-encoder-line-values")
      .add_line_settings(
        {motor.enc1, motor.enc2},
        gpiod::line_settings()
          .set_direction(gpiod::line::direction::INPUT)
          .set_edge_detection(gpiod::line::edge::BOTH)
          .set_bias(gpiod::line::bias::PULL_UP)
          // No debounce: on this Pi 5 (kernel 6.18) any debounce period, even 1 us,
          // stops all edge events. The encoder's comparators have built-in hysteresis.
      )
      .do_request()
  ), motor_(motor), encA_(motor.enc1) {
    // Start from the real line levels so the first edge decodes against the right state
    encState_ = Quadrature::state(
      motorEncsReqs_.get_value(motor.enc1) == gpiod::line::value::ACTIVE,
      motorEncsReqs_.get_value(motor.enc2) == gpiod::line::value::ACTIVE);
  };

  void MotorGpiod::forward(float speed) {
    motorInsReqs_.set_values({gpiod::line::value::ACTIVE, gpiod::line::value::INACTIVE});
  }

  void MotorGpiod::reverse(float speed) {
    motorInsReqs_.set_values({gpiod::line::value::INACTIVE, gpiod::line::value::ACTIVE});
  }

  void MotorGpiod::brake(bool isCoast) {
    if (isCoast) {
      motorInsReqs_.set_values({gpiod::line::value::INACTIVE, gpiod::line::value::INACTIVE});
    } else {
      motorInsReqs_.set_values({gpiod::line::value::ACTIVE, gpiod::line::value::ACTIVE});
    }
  }

  std::int64_t MotorGpiod::readEncoderTicksBlocking(std::chrono::nanoseconds ns) {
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