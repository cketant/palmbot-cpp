#pragma once

class SPIBus {

  public:
    SPIBus() = default;
    virtual ~SPIBus() = default;

    SPIBus(const SPIBus&) = delete;
    SPIBus& operator=(const SPIBus&) = delete;
    SPIBus(SPIBus&&) = delete;
    SPIBus& operator=(SPIBus&&) = delete;
};
