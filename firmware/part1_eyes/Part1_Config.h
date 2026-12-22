#pragma once
#include <Arduino.h>

// ESP32-C3 SuperMini pinout (Part 1: USB Type-C + OLED + Button + IMU)
#define I2C_SDA        4
#define I2C_SCL        5
#define PIN_BTN        20
#define LED_PIN        10

#define SCREEN_W       128
#define SCREEN_H       64
#define HEADER_H       15
#define BODY_Y         16
#define LONG_PRESS_MS  850
