# PBL Arcade Games

ESP32-S3 + SSD1306 OLED arcade firmware with joystick controls.

## Included

- `oled_games/oled_games.ino`: menu-driven arcade build with Snake, Flappy, Car Dodge, Pong, Breakout, Space Dodge, Catch, Runner, Maze, Shooter, Reaction, Target, and Race-style mini games.
- `snake_only/snake_only.ino`: smaller standalone Snake build.
- `joystick_oled_calibration/`: joystick calibration helper.

## Hardware

- ESP32-S3 board
- SSD1306 128x64 I2C OLED
- Analog joystick with push button

Default pins:

| Part | GPIO |
| --- | --- |
| OLED SDA | 8 |
| OLED SCL | 9 |
| Joystick VRX | 1 |
| Joystick VRY | 2 |
| Joystick SW | 4 |

Power joystick from 3.3V.

## Arduino Libraries

- Adafruit SSD1306
- Adafruit GFX Library

## Status

Prototype firmware from the PBL hardware experiments.
