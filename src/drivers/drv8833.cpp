#include "drv8833.h"

DRV8833::DRV8833(
  const pins::MotorEncoder& encoder1, 
  const pins::MotorEncoder& encoder2, 
  const pins::Gpio& standby,
  std::string gpioChipPath) : encoder1_(encoder1, std::filesystem::path{gpioChipPath}), 
  encoder2_(encoder2, std::filesystem::path{gpioChipPath}), 
  nSleep_(standby), 
  nSleepReq_(
    gpiod::chip(gpioChipPath)
      .prepare_request()
      .set_consumer("set-nsleep")
      .add_line_settings(
        standby, 
        gpiod::line_settings().set_direction(
          gpiod::line::direction::OUTPUT
        ))
      .set_output_values({gpiod::line::value::INACTIVE})
      .do_request()
    ) {
      configure();
    }

DRV8833::~DRV8833(){
  nSleepReq_.set_value(nSleep_, gpiod::line::value::INACTIVE);
}

bool DRV8833::configure() {
  nSleepReq_.set_value(nSleep_, gpiod::line::value::ACTIVE);
  return true;
}

bool DRV8833::turnOn(bool isOn) {
  if (isOn) {
    nSleepReq_.set_value(nSleep_, gpiod::line::value::ACTIVE);
  } else {
    nSleepReq_.set_value(nSleep_, gpiod::line::value::INACTIVE);
  }
  return true;
}

std::int64_t DRV8833::readLeftMotorEncoderTicks(std::chrono::nanoseconds timeout) {
  return encoder1_.readEncoderTicksBlocking(timeout);
}

std::int64_t DRV8833::readRightMotorEncoderTicks(std::chrono::nanoseconds timeout) {
  return encoder2_.readEncoderTicksBlocking(timeout);
}