#pragma once

#include "drivers/drv8833.h"
#include "drivers/motor_pca9685.h"
#include "hal/i2c_bus.h"

namespace SystemIdentification {

/**
 * Duty versus speed curve for each wheel, to size the feedforward and limits of a
 * closed-loop speed controller. Run with the wheels off the ground.
 *
 * For each wheel and direction, the duty steps up from rest to 1.0 and back down,
 * so the rows show where the wheel starts (going up) and where it stalls (coming down).
 * At each step it waits for the speed to settle, then measures over 10 windows and
 * records the mean and spread. The other wheel coasts. Rows are written as they are
 * measured, so a run stopped with Ctrl-C keeps what it measured.
 */
void dutySpeedSweep(MotorPCA9685& motors, DRV8833& drv8833, I2CBus& bus);

}  // namespace SystemIdentification
