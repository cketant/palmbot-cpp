#pragma once
#include <cstdint>
/****************************************************************
Single source of truth for the Palmbot wiring map.

Pure data, no hardware imports -- this module is importable on any machine,
so fakes and tests can reason about the wiring without a Pi attached.
All numbers are BCM GPIO, matching gpiozero's default numbering.

########################################################

  # Pi 5 #        # JPT #        # DRV8833 #        # MAX98357A/I2S #      # LED RING #      # I2C #

# --------------------------------------------------------------------------------------------------------------------------------

######## WHEEL 1, MOTOR B

# ENCODERS (Pololu #5141, go by the encoder board's pad labels: this cable's colours differ from Pololu's)
  # 3V3            yellow  VCC       (3.3 V only: outputs have 10k pull-ups to VCC)
  # GPIO 25        white   A OUT
  # GPIO 24        blue    B OUT
  # GND            green   GND
  # GPIO 5                           BIN1
  # GPIO 6                           BIN2


######## WHEEL 2, MOTOR A

# ENCODERS
  # 3V3            yellow  VCC
  # GPIO 17        white   A OUT
  # GPIO 27        blue    B OUT
  # GND            green   GND
  # GPIO 16                          AIN1
  # GPIO 12                          AIN2

######## GENERAL

  # GPIO 23                          STBY

# --------------------------------------------------------------------------------------------------------------------------------

  # GPIO 18                                               BCLK
  # GPIO 19                                               LRCLK
  # GPIO 21                                               DIN

# --------------------------------------------------------------------------------------------------------------------------------

  # GPIO 10                                                                SPI MOSI

# --------------------------------------------------------------------------------------------------------------------------------

  # GPIO 2                                                                                    SDA
  # GPIO 3                                                                                    SCL

# --------------------------------------------------------------------------------------------------------------------------------


***************************************************************/

namespace pins {
  using Gpio = std::uint8_t;

  inline constexpr Gpio SDA = 2;
  inline constexpr Gpio SCL = 3;
  
  inline constexpr Gpio SPI_MOSI = 10;

  inline constexpr Gpio I2S_BCLK = 18;
  inline constexpr Gpio I2S_LRCLK = 19;
  inline constexpr Gpio I2S_DIN = 21;

  inline constexpr Gpio VL53L0X_INTERRUPT = 26;

  /**
   * GPIOs of the motor encoders
   */
  struct MotorEncoder {
    Gpio enc1;
    Gpio enc2;
  };

  // Checked on hardware 2026-12-21: driving in1 turns each wheel forward and gives positive ticks.
  // The right motor's enc1/enc2 are swapped (B OUT first) because it is mirrored.
  inline constexpr MotorEncoder leftMotor { 25, 24 };
  inline constexpr MotorEncoder rightMotor { 27, 17 };
  inline constexpr Gpio MOTOR_STANDBY = 23;
  
}