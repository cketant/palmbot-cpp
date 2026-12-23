#pragma once

#include <drivers/drv8833.h>

#include <hal/i2c_device.h>
#include <cstdint>
#include <optional>

class MotorPCA9685: public I2CDevice {

  public:

   enum PWMChannel {
    // RIGHT MOTOR
    AIN1_CHANNEL=9, AIN2_CHANNEL=8, 
    // LEFT MOTOR
    BIN1_CHANNEL=11, BIN2_CHANNEL=10
   };

   enum WheelDirection {
      l=0x01, r=0x02
   };
   
   struct Wheel {
    WheelDirection direction;
    PWMChannel in1;
    PWMChannel in2;
   };

   struct PCADuty {
    std::uint16_t on;
    std::uint16_t off;
   };

    MotorPCA9685(I2CBus& bus,
      DRV8833& drv8833, 
      std::uint8_t deviceAddr = 0x41, 
      const std::string deviceName = "MOTOR_PCA9685");

    ~MotorPCA9685() override;
    
    /*
    The left wheel
    */
    const Wheel LEFT {l, BIN1_CHANNEL, BIN2_CHANNEL};
    /*
    The right wheel
    */
    const Wheel RIGHT {r, AIN1_CHANNEL, AIN2_CHANNEL};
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
    Bit 12 of a 13-bit ON or OFF count (bit 4 of the _H byte): forces the
    output fully on (in ON) or fully off (in OFF). Full off wins if both are set
    */
    static constexpr std::uint16_t FULL = 0x1000;
    /*
    Duty for the lowest non-zero speed, as a fraction of the period. Below it the
    wheels do not turn: the deadband sweep (2026-12-21, wheels off the ground) found the
    worst case, the left wheel in reverse, starts between 0.25 and 0.30
    */
    static constexpr float MIN_DUTY = 0.30f;
    /*
    Duty for full speed, as a fraction of the period
    */
    static constexpr float MAX_DUTY = 1.0f;
    /*
    Duty with the output held low
    */
    static constexpr PCADuty DUTY_OFF {0, FULL};
    /*
    Duty with the output held high
    */
    static constexpr PCADuty DUTY_ON {FULL, 0};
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
   static constexpr std::uint16_t REFRESH_RATE = 1000;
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
    std::uint8_t whoAmI() override;
    /*
    Forward at speed [0, 1]
    */
    void forward(float speed=1.0);
    /*
    Reverse at speed [0, 1]
    */
    void reverse(float speed=1.0);
    /*
    Pivot Left at speed [0, 1]
    */
    void pivotLeft(float speed=1.0);
    /*
    Pivot Right at speed [0, 1]
    */
    void pivotRight(float speed=1.0);
    /*
    Break abruptly
    */
    void brake();
    /*
    Coast to a stop
    */
    void coast();
    /*
    Drive one wheel at a raw duty in [-1, 1]: the sign sets the direction (positive is
    forward), 0 coasts that wheel. Unlike the moves above there is no MIN_DUTY offset,
    so it can command duties inside the deadband. For calibration and speed control
    */
    bool setWheelDuty(const Wheel& wheel, float duty);

  private:
    /**
     * Set the actual Pulse
     */
    bool setDuty(std::uint8_t channel, std::uint16_t on, std::uint16_t off);
    /*
    Set a channel from a PCADuty
    */
    bool setDuty(std::uint8_t channel, PCADuty duty);
    /*
    Map speed (0, 1] onto duty [MIN_DUTY, MAX_DUTY]; speed 0 or less is off
    */
    MotorPCA9685::PCADuty convertSpeedToDuty(float speed);
    /*
    Map a duty fraction [0, 1] onto PCA9685 on/off counts; 0 or less is off, 1 or more is on
    */
    static PCADuty dutyFractionToPCA(float duty);
    /*
    The H-Bridge in order to turn on/off
    */
    DRV8833& drv8833_;
};  