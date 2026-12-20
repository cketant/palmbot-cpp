#pragma once
#include <cstdio>
#include <cstring>
#include <optional>
#include <utility>

#include "hal/i2c_bus.h"
#include "models/measurement.h"

class I2CDevice {

  public:

    /**
     * The value of the whoami register (0x75) 
     * for the device
     * 
     * @return the WHO_AM_I value
     */
    virtual std::uint8_t whoAmI() = 0;

    /**
     * Read the sensor data and return the measurements
     */
    virtual std::optional<Measurement> measurement() = 0;

    /**
     * Configure the device 
     */
    virtual bool configure() = 0;

    /**
     * Wake the device
     */
    virtual bool wake() = 0;

    /**
     * Reset the registers of the device
     */
    virtual bool reset() = 0;
    
  protected:
    /**
     * I2C Bus
     */
    I2CBus& bus_;
    /**
     * The address of the device on the bus
     */
    const std::uint8_t addr_;
    /**
     * The name of the device/sensor
     */
    const std::string deviceName_;
    /**
     * Register for the WHO_AM_I identifier for device
     */
    static constexpr uint8_t WHO_AM_I_REG = 0x75;

    virtual ~I2CDevice() = default;

    I2CDevice& operator=(const I2CDevice&) = delete;

    I2CDevice(const I2CDevice&) = delete;

    I2CDevice(I2CBus& bus, const std::uint8_t deviceAddr, const std::string  deviceName)
        : bus_(bus), addr_(deviceAddr), deviceName_(std::move(deviceName)) {};

};