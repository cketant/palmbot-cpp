#pragma once

#include "drivers/drv8833.h"
#include "drivers/motor_pca9685.h"

namespace SystemIdentification {

/**
 * Step response of both wheels together, to size a speed controller's gains and loop
 * rate. Run with the wheels off the ground.
 *
 * Each step holds the "from" state until the speed settles, records 100 ms before the
 * change and 1 s after it, every 5 ms. "coast" and "brake" steps show how the wheels spin
 * down. Each step runs 3 times. t_ms is relative to the change; tick counts are cumulative
 * from the start of each recording; the rates are over the trailing 20 ms.
 */
void stepResponse(MotorPCA9685& motors, DRV8833& drv8833);

}  // namespace SystemIdentification
