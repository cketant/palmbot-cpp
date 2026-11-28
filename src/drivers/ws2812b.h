#pragma once

#include <string>

#include <hal/spi_device.h>
#include <config/pins.h>

/**
 * 12 Bit WS2812B RGB LED Ring
 */
class WS2812B: public SPIDevice {

  public:
    WS2812B(const pins::Gpio& mosi, 
      std::string spiPath = "/dev/spidev0.0");

    ~WS2812B();

    void stopping();

    void turning();

    void forward();

  private:
    
    

};