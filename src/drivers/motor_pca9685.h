#pragma once

#include <hal/i2c_device.h>
#include <cstdint>
#include <optional>

class MotorPCA9685: public I2CDevice {

  public:

   enum PWMChannel {
    // RIGHT MOTOR
    AIN1_CHANNEL=0x09, AIN2_CHANNEL=0x08, 
    // LEFT MOTOR
    BIN1_CHANNEL=0x11, BIN2_CHANNEL=0x10
   };

    MotorPCA9685(I2CBus& bus, 
      std::uint8_t deviceAddr = 0x41, 
      const std::string deviceName = "MOTOR_PCA9685");

    ~MotorPCA9685() override;
    /**
     * 
     */
    bool configure() override;
    /**
     * Restart and clear all the pwm channels
     */
    bool reset() override;
    /**
     * 
     */
    bool wake() override;
    /**
     * There's no measurement associated with this driver
     */
    std::optional<Measurement> measurement() override;
    /**
     * 
     */
    bool setServoDegree(PWMChannel channel, std::uint8_t degrees);
    /**
     * 
     */
    std::uint8_t whoAmI() override;
    /*
    Minimum degrees to prevent stalling for tilt
    */
   static constexpr std::uint8_t TOP_MIN_DEGREES = 150;
    /*
    Maximum degrees to prevent stalling for tilt
    */
   static constexpr std::uint8_t TOP_MAX_DEGREES = 170;
    /*
    Minimum degrees to prevent stalling for pan
    */
   static constexpr std::uint8_t BOTTOM_MIN_DEGREES = 5;
    /*
    Maximum degrees to prevent stalling for pan
    */
   static constexpr std::uint8_t BOTTOM_MAX_DEGREES = 175;
    /*
    */
    static constexpr std::uint8_t MODE_1_REGISTER = 0x00;
    /*
    */
    static constexpr std::uint8_t LED0_ON_L_REGISTER = 0x06;
    /*
    High byte of the "all channels OFF" register
    */
    static constexpr std::uint8_t ALL_LED_OFF_H_REGISTER = 0xFD;
    /*
    Bit 4 of an OFF_H register: forces the output fully off
    */
    static constexpr std::uint8_t LED_FULL_OFF = 0x10;
    /*
    Mode 1 Auto-Increment
    */
    static constexpr std::uint8_t MODE_1_AI = 0x20;
    /*
    Mode 1 sleep
    */
    static constexpr std::uint8_t MODE_1_SLEEP = 0x10;
    /*
    Total number of steps that represent a single period of the
    refresh rate
    */
   static constexpr std::uint16_t TOTAL_STEPS = 4096;
   /*
   The refresh rate for the PWM in Hz
   */
   static constexpr std::uint8_t REFRESH_RATE = 50;

  private:
    /**
     * Set the actual Pulse
     */
    bool setServoPWM(std::uint8_t channel, std::uint16_t on, std::uint16_t off);
    /*
    Degrees to Microseconds
     */
    std::uint16_t degreesToUs(std::uint8_t degrees);
    /*
    Microseconds to ticks
     */
    std::uint16_t usToTicks(std::uint16_t pulseUs);

};  