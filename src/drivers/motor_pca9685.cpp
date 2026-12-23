#include "motor_pca9685.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <thread>

MotorPCA9685::MotorPCA9685(I2CBus& bus, 
  DRV8833& drv8833,
  const std::uint8_t deviceAddr, 
  const std::string deviceName): I2CDevice(bus, deviceAddr, deviceName), drv8833_(drv8833){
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

uint8_t MotorPCA9685::whoAmI(){
  // The PCA9685 has no ID register, so report the address it answers on
  return addr_;
};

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
  // The chip keeps its last outputs if a previous run died, so stop both motors first
  std::array<std::uint8_t, 2> allOff {ALL_LED_OFF_H_REGISTER, LED_FULL_OFF};
  if (!bus_.writeReg(addr_, allOff)){
    throw std::runtime_error("Unable to write to register");
  }

  // Put to sleep first 
  std::array<std::uint8_t, 2> sleepBuff {MODE_1_REGISTER, 0x30};
  if (!bus_.writeReg(addr_, sleepBuff)){
    throw std::runtime_error("Unable to write to register");
  }

  // set prescaler to 1kHz (can only set prescale when sleep)
  std::array<std::uint8_t, 2> prescaleBuff {0xFE, 0x5};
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

bool MotorPCA9685::setDuty(std::uint8_t channel, std::uint16_t on, std::uint16_t off) {
  // Each channel has 4 registers (ON_L, ON_H, OFF_L, OFF_H) from LED0_ON_L; auto-increment
  // (MODE1 AI) lets one write fill all 4
  std::array<std::uint8_t, 5> outBuff {
    static_cast<std::uint8_t>(LED0_ON_L_REGISTER + 4 * channel), 
    static_cast<std::uint8_t>(on),
    static_cast<std::uint8_t>((on >> 8)),
    static_cast<std::uint8_t>(off),
    static_cast<std::uint8_t>((off >> 8)),
  };
  return bus_.writeReg(addr_, outBuff); 
}

bool MotorPCA9685::setDuty(std::uint8_t channel, PCADuty duty) {
  return setDuty(channel, duty.on, duty.off);
}

MotorPCA9685::PCADuty MotorPCA9685::convertSpeedToDuty(float speed) {
  // NaN fails both comparisons, so it is treated as stop
  if (!(speed > 0.0f)) return DUTY_OFF;
  speed = std::min(speed, 1.0f);

  // Any non-zero speed starts at MIN_DUTY, so even the slowest command turns the wheels
  return dutyFractionToPCA(MIN_DUTY + speed * (MAX_DUTY - MIN_DUTY));
}

MotorPCA9685::PCADuty MotorPCA9685::dutyFractionToPCA(float duty) {
  // NaN fails the comparison, so it is treated as off
  if (!(duty > 0.0f)) return DUTY_OFF;
  if (duty >= 1.0f) return DUTY_ON;
  // Output goes high at count 0 and low at count `off`: duty = off / 4096
  const auto off = static_cast<std::uint16_t>(duty * TOTAL_STEPS + 0.5f);
  return PCADuty{0, off};
}

bool MotorPCA9685::setWheelDuty(const Wheel& wheel, float duty) {
  // As in the moves below: the input being turned off is written first, so a change of
  // direction passes through coast rather than a brief brake
  if (duty > 0.0f) {
    return setDuty(wheel.in2, DUTY_OFF) && setDuty(wheel.in1, dutyFractionToPCA(duty));
  }
  if (duty < 0.0f) {
    return setDuty(wheel.in1, DUTY_OFF) && setDuty(wheel.in2, dutyFractionToPCA(-duty));
  }
  return setDuty(wheel.in1, DUTY_OFF) && setDuty(wheel.in2, DUTY_OFF);
}

// Every move writes the input being turned off before the one being turned on, so
// switching direction passes through coast rather than a brief brake

void MotorPCA9685::forward(float speed) {
  const PCADuty d = convertSpeedToDuty(speed);
  setDuty(RIGHT.in2, DUTY_OFF); setDuty(LEFT.in2, DUTY_OFF);
  setDuty(RIGHT.in1, d); setDuty(LEFT.in1, d);
}

void MotorPCA9685::reverse(float speed) {
  const PCADuty d = convertSpeedToDuty(speed);
  setDuty(RIGHT.in1, DUTY_OFF); setDuty(LEFT.in1, DUTY_OFF);
  setDuty(RIGHT.in2, d); setDuty(LEFT.in2, d);
}

void MotorPCA9685::pivotLeft(float speed) {
  // Left wheel braked (both inputs high), right wheel forward: turns around the left wheel
  const PCADuty d = convertSpeedToDuty(speed);
  setDuty(LEFT.in1, DUTY_ON); setDuty(LEFT.in2, DUTY_ON);
  setDuty(RIGHT.in2, DUTY_OFF);
  setDuty(RIGHT.in1, d);
}

void MotorPCA9685::pivotRight(float speed) {
  // Right wheel braked (both inputs high), left wheel forward: turns around the right wheel
  const PCADuty d = convertSpeedToDuty(speed);
  setDuty(RIGHT.in1, DUTY_ON); setDuty(RIGHT.in2, DUTY_ON);
  setDuty(LEFT.in2, DUTY_OFF);
  setDuty(LEFT.in1, d);
}

void MotorPCA9685::coast() {
  // Both inputs low on each wheel: the motors spin down freely
  setDuty(RIGHT.in1, DUTY_OFF); setDuty(RIGHT.in2, DUTY_OFF);
  setDuty(LEFT.in1, DUTY_OFF); setDuty(LEFT.in2, DUTY_OFF);
}

void MotorPCA9685::brake() {
  // Both inputs high on each wheel: the DRV8833 shorts each motor, stopping it quickly
  setDuty(RIGHT.in1, DUTY_ON); setDuty(RIGHT.in2, DUTY_ON);
  setDuty(LEFT.in1, DUTY_ON); setDuty(LEFT.in2, DUTY_ON);
}
