#include <cstdio>
#include <iostream>
#include <chrono>
#include <string>
#include <thread>
#include <stop_token>

#include "config/pins.h"
#include "hal/linux_i2c_bus.h"
#include "drivers/mpu6050.h"
#include "drivers/vl53l0x.h"
#include "drivers/drv8833.h"
#include "drivers/ws2812b.h"
#include "drivers/pca9685.h"
#include "drivers/motor_pca9685.h"
#include "lib/shutdown.h"
#include "system_identification/duty_speed_sweep.h"
#include "system_identification/step_response.h"
#include "system_identification/stopping_distance.h"

void logging(MPU6050& mpu6050, VL53L0X& vl53l0x, DRV8833& drv8833) {
    rigtorp::SPSCQueue<LogMeasurement> queue(1024);
    std::atomic<std::int64_t> leftTicks {0};
    std::atomic<std::int64_t> rightTicks {0};
    std::atomic<float> currTofDist {-1};

    std::chrono::steady_clock::time_point::duration period = std::chrono::milliseconds(10);
    const auto loggingDuration = std::chrono::seconds(30);
    const auto timerStart = std::chrono::steady_clock::now();

    /**
     * Fill the Log Queue based on when we fetch the latest 
     * IMU readings. 
     */
    std::jthread imuThread{[&](std::stop_token st){
      auto next = std::chrono::steady_clock::now();
      std::int64_t lastLeftTicksCount {0};
      std::int64_t lastRightTicksCount {0};
      LogMeasurement log {};
      while((std::chrono::steady_clock::now() - timerStart) <= loggingDuration && !Shutdown::requested()) {
        next += period;

        // IMU 
        auto m = mpu6050.measurement();
        if (m) {
          log.tempC = std::get<IMUMeasurement>(m->data).tempC;
          log.timestamp = m->timestamp;
        } else {
          log.tempC = -1;
        }

        // Encoder
        std::int64_t currLeftTicksCount = leftTicks.load(std::memory_order_relaxed);
        std::int64_t currRightTicksCount = rightTicks.load(std::memory_order_relaxed);
        log.leftMotorticks = (currLeftTicksCount - lastLeftTicksCount);
        log.rightMotorticks = (currRightTicksCount - lastRightTicksCount);
        lastLeftTicksCount = currLeftTicksCount;
        lastRightTicksCount = currRightTicksCount;

        // TOF 
        log.distance = currTofDist;

        if (!queue.try_push(log)) std::cout << "Failed Push";
        std::this_thread::sleep_until(next);
      }
    }};

    /**
     * Accumulates the total number of encoder ticks
     */
    std::jthread encoderThread{[&](std::stop_token st){
      auto timeoutMS = std::chrono::milliseconds(50);
      while (!st.stop_requested()) {
        leftTicks.fetch_add(drv8833.readLeftMotorEncoderTicks(timeoutMS), std::memory_order_relaxed);
        rightTicks.fetch_add(drv8833.readRightMotorEncoderTicks(timeoutMS), std::memory_order_relaxed);
      }
    }};

    /**
     * Updates the latest value buffer representing the ToF distance
     */
    std::jthread tofThread{[&](std::stop_token st) {
      while (!st.stop_requested()) {
        auto m = vl53l0x.measurement();
        if (m) {
          float d = std::get<TOFMeasurement>(m->data).distance;
          currTofDist.store(d, std::memory_order_relaxed);
        }
      }
    }};

    std::jthread loggerThread([&](std::stop_token st) {
      std::optional<std::chrono::steady_clock::time_point> t0;
      while (true) {
        bool isStopping = st.stop_requested();
        if (LogMeasurement* log = queue.front()) {
          // log m
          if (!t0) t0 = log->timestamp;
          auto elapsedTime = std::chrono::duration<double>(log->timestamp - t0.value()).count();
          std::cout << "Time: " << elapsedTime << "s | " << "Temperature: " << log->tempC << "°C | " << "Left Ticks: " << log->leftMotorticks << " | " << "Right Ticks: " << log->rightMotorticks << " | ToF Distance: " << log->distance  << std::endl;
          queue.pop();
        } else if (isStopping && !queue.front()) {
          break;
        } else {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
      }
    });

    imuThread.join();
    encoderThread.request_stop();
    tofThread.request_stop();
    loggerThread.request_stop();
}

void driving(MotorPCA9685& pca9685) {
  auto duration = std::chrono::seconds(2);

  auto startLeft = std::chrono::steady_clock::now();
  while(std::chrono::steady_clock::now() - startLeft <= duration && !Shutdown::requested()) {
    pca9685.pivotLeft(0.05);
  }
}

void ledRing(WS2812B& ws2812) {
  if (ws2812.show(WS2812B::ColorSignal::red, true)) {
    std::cout << "SUCCESS";
  } else {
    std::cout << "FAILURE";
  }
}

void tof(VL53L0X& vl53l0x) {
  auto m = vl53l0x.measurement();
  if (m) {
    float meters = std::get<TOFMeasurement>(m->data).distance;
    std::cout << "Something in the way at " << meters << std::endl; 
  } else {
    std::cout << "Nothing in the way" << std::endl;
  }
}

void camera(PCA9685& pca9685) {

  // TOP 

  std::cout << "150" << std::endl;
  pca9685.setServoDegree(PCA9685::TOP_SERVO, 150);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "160" << std::endl;
  pca9685.setServoDegree(PCA9685::TOP_SERVO, 160);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "170" << std::endl;
  pca9685.setServoDegree(PCA9685::TOP_SERVO, 170);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  /***************************/

  // BOTTOM 
  std::cout << "5" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 5); // Looking all the way down - Problem
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "45" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 45);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "90" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 90);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "180" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 180);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  /***************************/

  // MIX

  std::cout << "150" << std::endl;
  pca9685.setServoDegree(PCA9685::TOP_SERVO, 150);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "45" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 45);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "160" << std::endl;
  pca9685.setServoDegree(PCA9685::TOP_SERVO, 160);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "180" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 180);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  /***************************/

  // RESET FOR Physical Config
  std::cout << "5" << std::endl;
  pca9685.setServoDegree(PCA9685::BOTTOM_SERVO, 5); // Looking all the way down - Problem
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

  std::cout << "170" << std::endl;
  pca9685.setServoDegree(PCA9685::TOP_SERVO, 170);
  if (!Shutdown::sleepFor(std::chrono::seconds(2))) return;

}

int main(int argc, char** argv) {
  // Before anything else: threads started earlier would not inherit the blocked signals
  Shutdown::install();

  try {
    LinuxI2CBus i2cBus("/dev/i2c-1");

    MPU6050 mpu6050(i2cBus);
    VL53L0X vl53l0x(i2cBus);
    DRV8833 drv8833(pins::leftMotor, pins::rightMotor, pins::MOTOR_STANDBY);
    // WS2812B ws2812b(pins::SPI_MOSI, "/dev/spidev0.0");
    PCA9685 pca9685(i2cBus);
    MotorPCA9685 mpca9685(i2cBus, drv8833);

    // logging(mpu6050, vl53l0x, drv8833);
    // driving(mpca9685);
    // Motor measurements, chosen on the command line: step (default), sweep, stop
    const std::string test = argc > 1 ? argv[1] : "step";
    if (test == "step") SystemIdentification::stepResponse(mpca9685, drv8833);              // wheels off the ground
    else if (test == "sweep") SystemIdentification::dutySpeedSweep(mpca9685, drv8833, i2cBus); // wheels off the ground
    else if (test == "stop") SystemIdentification::stoppingDistance(mpca9685, drv8833);     // wheels on the ground
    else std::fprintf(stderr, "unknown test '%s': use step, sweep or stop\n", test.c_str());
    // ledRing(ws2812b);
    // tof(vl53l0x);
    // camera(pca9685);
    Shutdown::sleepFor(std::chrono::milliseconds(1000));
    
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
  }
  // Reached on a signal too: the try block's objects have been destroyed by now
  return Shutdown::requested() ? Shutdown::EXIT_CODE : 0;
}
