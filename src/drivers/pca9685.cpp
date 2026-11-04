#include "pca9685.h"
#include <array>
#include <chrono>
#include <thread>

PCA9685::PCA9685(I2CBus& bus, 
  const std::uint8_t deviceAddr, 
  const std::string deviceName): I2CDevice(bus, deviceAddr, deviceName){}

PCA9685::~PCA9685() {
  // Set to sleep
  std::array<uint8_t, 2> sleepOut {MODE_1_REGISTER, 0x30};
  bus_.writeReg(addr_, sleepOut);
};

uint8_t PCA9685::whoAmI(){};


bool PCA9685::configure() {
  // set mode
  std::array<std::uint8_t, 2> outConf {MODE_1_REGISTER, 0x20};
  bus_.writeReg(addr_, outConf);
  return true;
};


bool PCA9685::reset() {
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

bool PCA9685::setServoDegree(std::uint8_t channel, std::uint8_t degrees) {
  return true;
}

bool PCA9685::setServoPulse(std::uint8_t channel, double pulse) {
  return true;
}

bool PCA9685::setServoPWM(std::uint8_t channel, std::uint16_t on, std::uint16_t off) {
  return true;
}