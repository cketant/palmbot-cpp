#pragma once

#include <gpiod.hpp>
#include <string>
#include <filesystem>
#include <chrono>

#include "config/pins.h"
#include "models/motor_encoder_reader.h"

/**
 * H-Bridge for controlling the wheels 
 */
class DRV8833 {

  public:

    DRV8833(const pins::MotorEncoder& encoder1, 
      const pins::MotorEncoder& encoder2, 
      const pins::Gpio& standby,
      std::string gpioChipPath = "/dev/gpiochip0");

    /**
     * Coast both motors (all IN lines low), then turn off the H-Bridge
     */
    ~DRV8833();

    bool configure();
    
    /*
    Turn on and off the H-Bridge
    */
    bool turnOn(bool isOn);

    std::int64_t readLeftMotorEncoderTicks(std::chrono::nanoseconds timeout);

    std::int64_t readRightMotorEncoderTicks(std::chrono::nanoseconds timeout);
    
  private:
    MotorEncoderReader encoder1_;
    MotorEncoderReader encoder2_;
    /**
     * NSleep Pin
     */
    pins::Gpio nSleep_;
    /**
     * The NSleep / StandBy Pin. Low means off
     * High means on.
     */
    gpiod::line_request nSleepReq_;
};