#include "motor_pca9685.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <thread>

MotorPCA9685::MotorPCA9685(I2CBus& bus, 
  const std::uint8_t deviceAddr, 
  const std::string deviceName): I2CDevice(bus, deviceAddr, deviceName){
    configure();
  }

MotorPCA9685::~MotorPCA9685() {
  // Force every output off, then stop the oscillator. Failures are ignored,
  // a destructor must not throw
  std::array<std::uint8_t, 2> allOff {ALL_LED_OFF_H_REGISTER, LED_FULL_OFF};
  std::array<std::uint8_t, 2> sleepOut {MODE_1_REGISTER, MODE_1_SLEEP | MODE_1_AI};
  bus_.writeReg(addr_, allOff);
  bus_.writeReg(addr_, sleepOut);
};

uint8_t MotorPCA9685::whoAmI(){};

bool MotorPCA9685::wake() {
  // Wake
  std::array<std::uint8_t, 2> wakeBuff {MODE_1_REGISTER, 0x20};
   bool result = bus_.writeReg(addr_, wakeBuff);
   if (!result) {
      throw std::runtime_error("Couldn't wake driver");
   }
     // takes 500ms for osc to be up and running
  std::this_thread::sleep_for(std::chrono::microseconds(500));
  return true;
}

std::optional<Measurement> MotorPCA9685::measurement() {
  return std::nullopt;
}

bool MotorPCA9685::configure() {
  // Put to sleep first 
  std::array<std::uint8_t, 2> sleepBuff {MODE_1_REGISTER, 0x30};
  if (!bus_.writeReg(addr_, sleepBuff)){
    throw std::runtime_error("Unable to write to register");
  }

  // set prescaler to 50hz (can only set prescale when sleep)
  std::array<std::uint8_t, 2> prescaleBuff {0xFE, 0x79};
  if (!(bus_.writeReg(addr_, prescaleBuff))){
    throw std::runtime_error("Unable to write to register");
  }

  wake();

  // restart
  std::array<std::uint8_t, 2> outConf {MODE_1_REGISTER, 0xA0};
  if (!(bus_.writeReg(addr_, outConf))) {
    throw std::runtime_error("Unable to write to register");
  }

  return true;
};

bool MotorPCA9685::reset() {
  std::array<uint8_t, 1> modeIn {};
  // First check to see if we're in middle of restart
  if (bus_.readReg(addr_, MODE_1_REGISTER, modeIn)) {
    // check if restart is on
    if (bus_.isBitSet(modeIn[0], 7)) {
      // clear SLEEP, keep restart bit off
      std::array<std::uint8_t, 2> clearOut {MODE_1_REGISTER, 0x20};
      bus_.writeReg(addr_, clearOut);
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    } 
    // restart by turning restart bit on 
    std::array<std::uint8_t, 2> resetOut {MODE_1_REGISTER, 0xA0};
    bus_.writeReg(addr_, resetOut);  
  } else {
    throw std::runtime_error("Unable to read register");
    return false;
  }
  return true;
}

std::uint16_t MotorPCA9685::degreesToUs(std::uint8_t degrees) {
  // pulse_us = min_us + angle / max_angle * (max_us - min_us)
  constexpr std::uint32_t MIN_US = 1000;
  constexpr std::uint32_t MAX_US = 2000;
  constexpr std::uint32_t MAX_DEGREES = 180;
  // 32-bit intermediate so angle * range can't overflow, multiply before dividing
  const std::uint32_t angle = std::min<std::uint32_t>(degrees, MAX_DEGREES);
  return static_cast<std::uint16_t>(MIN_US + angle * (MAX_US - MIN_US) / MAX_DEGREES);
}

std::uint16_t MotorPCA9685::usToTicks(std::uint16_t pulseUs) {
  // ticks = round(pulse_us / period_us * 4096)
  constexpr std::uint32_t PERIOD_US = 1'000'000 / REFRESH_RATE;
  return static_cast<std::uint16_t>(
      (static_cast<std::uint32_t>(pulseUs) * TOTAL_STEPS + PERIOD_US / 2) / PERIOD_US);
}

bool MotorPCA9685::setServoPWM(std::uint8_t channel, std::uint16_t on, std::uint16_t off) {
  // ON
  std::array<std::uint8_t, 5> outBuff {
    channel, 
    static_cast<std::uint8_t>(on),
    static_cast<std::uint8_t>((on >> 8)),
    static_cast<std::uint8_t>(off),
    static_cast<std::uint8_t>((off >> 8)),
  };
  return bus_.writeReg(addr_, outBuff); 
}

bool MotorPCA9685::setServoDegree(PWMChannel channel, std::uint8_t degrees) {
  // Valid range is from 0 - 180, default to the corresponding bound
  std::uint8_t d; 
  if (channel == TOP_SERVO) {
    d = std::clamp<std::uint8_t>(degrees, TOP_MIN_DEGREES, TOP_MAX_DEGREES);
  } else {
    d = std::clamp<std::uint8_t>(degrees, BOTTOM_MIN_DEGREES, BOTTOM_MAX_DEGREES);
  }
  std::uint16_t pwmUs = degreesToUs(d);
  std::uint16_t ticks = usToTicks(pwmUs);
  return setServoPWM(channel, 0, ticks);
}
