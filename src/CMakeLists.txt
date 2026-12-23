# PalmCore
add_library(PalmCore)
target_sources(PalmCore
  PRIVATE
    hal/linux_i2c_bus.cpp

    drivers/mpu6050.cpp
    drivers/vl53l0x.cpp
    drivers/drv8833.cpp
    drivers/ws2812b.cpp
    drivers/pca9685.cpp
    drivers/motor_pca9685.cpp
    
    lib/conversion_math.cpp
    lib/shutdown.cpp

    models/motor_encoder_reader.cpp

    system_identification/measurement_utils.cpp
    system_identification/duty_speed_sweep.cpp
    system_identification/step_response.cpp
    system_identification/stopping_distance.cpp
  PUBLIC
    config/pins.h

    hal/i2c_bus.h
    hal/i2c_device.h
    hal/linux_i2c_bus.h

    drivers/mpu6050.h
    drivers/vl53l0x.h
    drivers/drv8833.h
    drivers/ws2812b.h
    drivers/pca9685.h
    drivers/motor_pca9685.h

    lib/conversion_math.h
    lib/quadrature.h
    lib/shutdown.h
    lib/SPSCQueue.h
    
    models/measurement.h
    models/motor_encoder_reader.h

    system_identification/measurement_utils.h
    system_identification/duty_speed_sweep.h
    system_identification/step_response.h
    system_identification/stopping_distance.h
)
target_include_directories(PalmCore
  PUBLIC
    .
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET libgpiodcxx)
find_package(Threads REQUIRED)
target_link_libraries(PalmCore PUBLIC PkgConfig::GPIOD Threads::Threads)