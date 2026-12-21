# Palm Bot – Raspberry Pi Pin Out

## I2C

| Wire color | Signal | Pi pin |
|---|---|---|
| Red | 3V3 | |
| Black | GND | |
| Green | SDA | GPIO 2 (Pin 3) |
| Grey | SCL | GPIO 3 (Pin 5) |

## LED data

GPIO 10 / Pin 19 = **MOSI** – LED (orange)

## Motors

| Signal | Left motor | Right motor |
|---|---|---|
| In 1 | PCA9685 Ch 11 (BIN1) | PCA9685 Ch 9 (AIN1) |
| In 2 | PCA9685 Ch 10 (BIN2) | PCA9685 Ch 8 (AIN2) |
| En 1 | GPIO 25 / Pin 22 | GPIO 27 / Pin 13 |
| En 2 | GPIO 24 / Pin 18 | GPIO 17 / Pin 11 |
| STBY | GPIO 23 / Pin 16 (shared) | |

## H-Bridge

| Input | Connects to |
|---|---|
| AIN1 | PCA9685 Ch 9 |
| AIN2 | PCA9685 Ch 8 |
| BIN1 | PCA9685 Ch 11 |
| BIN2 | PCA9685 Ch 10 |
| GND | GND |

| Power / output | Connects to |
|---|---|
| VM | 5V0 |
| AO1 | Right motor |
| AO2 | Right motor |
| BO2 | Left motor |
| BO1 | Left motor |

## Arducam pan-tilt (I2C)

| Wire color | Connects to |
|---|---|
| Red | 5V0 |

## LED ring

| Wire color | Connects to |
|---|---|
| Red | 5V0 + resistor |
| Black | GND |
| Green | MOSI (GPIO 10 / Pin 19) |

## MAX98357

| Wire color | Pi pin | MAX98357 pin |
|---|---|---|
| Red | 3V3 | Vin |
| Black | GND | GND |
| Green | GPIO 21 (Pin 40) | DIN |
| White | GPIO 18 (Pin 12) | BCLK |
| Orange | GPIO 19 (Pin 35) | LRC |

## JST cable (encoder power)

| Wire color | Signal | Pi pin |
|---|---|---|
| Blue | Encoder Vcc | 3V3 |
| Green | Encoder GND | GND |
