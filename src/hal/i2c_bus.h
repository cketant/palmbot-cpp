#pragma once

#include <cstdint>
#include <span>

class I2CBus {

  public:
    I2CBus() = default;
    virtual ~I2CBus() = default;

    I2CBus(const I2CBus&) = delete;
    I2CBus& operator=(const I2CBus&) = delete;

    I2CBus(I2CBus&&) = delete;
    I2CBus& operator=(I2CBus&&) = delete;

    /**
     * @param deviceAddr Address of the device on I2C bus
     * @param cursorReg The address of the register where to start the cursor
     * @param in The in buffer
     */
    virtual bool readReg(std::uint8_t deviceAddr, std::uint8_t cursorReg, std::span<std::uint8_t> in) = 0;
    
    /**
     * The first byte in the out buffer sets the cursor to the register. The remaining bytes
     * are set to the each register at the cursor register then the following registers.
     * @param deviceAddr Address of the device on I2C bus
     * @param out The out buffer
     */
    virtual bool writeReg(std::uint8_t deviceAddr, std::span<std::uint8_t> out) = 0;

    /**
     * Check if a bit is set on a byte
     * 
     * @param registerValue The value of the 8-bit register, the whole byte
     * @param position The position of the bit we want to check. Positioning of a byte starts at the end and starts at idx 0.
     */
    virtual bool isBitSet(std::uint8_t registerValue, unsigned position) = 0;
    
};