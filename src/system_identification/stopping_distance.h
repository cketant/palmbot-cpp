#pragma once

#include "drivers/drv8833.h"
#include "drivers/motor_pca9685.h"

namespace SystemIdentification {

/**
 * Stopping distance on the ground: drive at a duty until the speed settles, then coast
 * or brake, and measure how far and how long each wheel takes to stop. Needs the wheels
 * on the ground and about 0.5 m clear in front and behind: runs alternate forward and
 * reverse so the robot ends near where it started.
 *
 * Distances are in encoder ticks and in mm (42 mm wheels, 1807 ticks per wheel revolution).
 */
void stoppingDistance(MotorPCA9685& motors, DRV8833& drv8833);

}  // namespace SystemIdentification
