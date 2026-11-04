#pragma once
#include <hal/i2c_device.h>
#include <cstdint>
#include <optional>

class PCA9685: public I2CDevice {

  public:
    PCA9685(I2CBus& bus, 
      std::uint8_t deviceAddr = 0x40, 
      const std::string deviceName = "PCA9685");

    ~PCA9685() override;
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
    bool setServoDegree(std::uint8_t channel, std::uint8_t degrees);
    /**
     * 
     */
    std::uint8_t whoAmI() override;
    /*
    */
    static constexpr std::uint8_t MODE_1_REGISTER = 0x00;
    /*
    */
    static constexpr std::uint8_t LED0_ON_L_REGISTER = 0x06;

  private:
    /**
     * 
     */
    bool setServoPulse(std::uint8_t channel, double pulse);
    /**
     * 
     */
    bool setServoPWM(std::uint8_t channel, std::uint16_t on, std::uint16_t off);

};  