# Joystick OLED Calibration Test

This is a one-file Arduino sketch for testing and calibrating a joystick with an SSD1306 128x64 OLED on an ESP32-S3.

## What It Does

The OLED asks you to hold the joystick in five positions:

1. Center
2. Up
3. Down
4. Left
5. Right

After calibration, it shows live joystick values and the detected direction: `CENTER`, `UP`, `DOWN`, `LEFT`, `RIGHT`, or `CLICK`.

Press the joystick button during the live test to run calibration again.

## Why This Exists

Joystick modules are often rotated, wired differently, or do not center exactly at `2048`. Fixed thresholds can make directions wrong, for example `DOWN` showing as `LEFT`.

This sketch learns the real analog values for each direction, then detects movement using the calibrated direction points.

## Pins

| Part | Pin | ESP32-S3 GPIO |
| --- | --- | --- |
| OLED | SDA | GPIO 8 |
| OLED | SCL | GPIO 9 |
| OLED | VCC | 3.3V |
| OLED | GND | GND |
| Joystick | VRX | GPIO 1 |
| Joystick | VRY | GPIO 2 |
| Joystick | SW | GPIO 4 |
| Joystick | VCC | 3.3V |
| Joystick | GND | GND |

Important: power the joystick from **3.3V**, not 5V. ESP32-S3 analog pins are not 5V tolerant.

## Required Libraries

Install these in Arduino IDE Library Manager:

- Adafruit SSD1306
- Adafruit GFX Library

## Upload

Open `joystick_oled_calibration.ino` in Arduino IDE, select your ESP32-S3 board, enable USB CDC on boot if needed, and upload.

