#pragma once

#include <span>
#include <cstdint>
#include <config/pins.h>

/**
 * 12 Bit WS2812B RGB LED Ring
 */
class WS2812B {

  public:
    WS2812B(const pins::Gpio& mosi, 
      const char* spiPath = "/dev/spidev0.0");

    ~WS2812B();
      
    /*
    Configure the SPI Bus
    */
    bool configure();
    /*
    Turn off all the lights
    */
    bool clear();
    /*
    The RGB to send to the LED Bit 3 byte (24-bits) per 
    LED Bit
    */
    struct RGB {
      std::uint8_t r, g, b;
    };
    /*
    The signals of colors
    */
    enum ColorSignal {
      off, stop, loading, red, blue, yellow, green
    };
    /*
    Show the color 
    */
    bool show(ColorSignal signal, bool isLoading);

  private:
      /*
      File Descriptor
      */
      int fd_ = -1;
      /*
      Path to the SPI 
      */
      const char* spiPath_;
      /*
      Pin of the MOSI
      */
      const pins::Gpio& mosiPin_;
      /*
      Write Master to Slave
       */
      bool write(std::span<std::uint8_t> buff);
      /*
      Show the RGB color. G goes first then R then B.
      Shows a single color for all the LED bits (12 of them)
      */
      bool fill(RGB& rgb);
      /*
      */
      bool loadingFill(RGB& rgb);
};