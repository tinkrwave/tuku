#pragma once
#include <Arduino.h>

// ================== WIFI & NTP TIME SETTINGS ==================
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASS       "YOUR_WIFI_PASSWORD"
#define NTP_SERVER_1    "pool.ntp.org"
#define NTP_SERVER_2    "time.google.com"
#define UTC_OFFSET_SEC  20700   // Nepal Time (+5:45 = 20700s)

// ================== HARDWARE PINOUT (ESP32-C3 SuperMini) ==================
#define I2C_SDA       4
#define I2C_SCL       5
#define PIN_ENC_A     0
#define PIN_ENC_B     3
#define PIN_BTN       20
#define LED_PIN       10

// ================== DUAL-COLOR OLED LAYOUT CONSTANTS ==================
#define SCREEN_W      128
#define SCREEN_H      64
#define HEADER_H      15
#define BODY_Y        16

// ================== TIMING CONSTANTS ==================
#define LONG_PRESS_MS 850

// ================== MPU6050 SAND TIMER FLIP AXIS ==================
#define FLIP_AXIS_INDEX     1
#define FLIP_AXIS_SIGN      1

// ================== SAND TIMER DURATION BOUNDS (MINUTES) ==================
#define SAND_MIN_MINUTES    1
#define SAND_MAX_MINUTES    60
#define SAND_ENCODER_STEP   1

// ================== ROTARY ENCODER CALIBRATION ==================
#define ENC_REVERSE           0
#define ENC_STEPS_PER_DETENT  2
#define ENC_DEBOUNCE_US       1200UL
#define ENC_DETENT_COOLDOWN_MS 25UL

// ================== SPEAKER (GPIO 2) ==================
#define PIN_SPEAKER        2
#define SPEAKER_MUTED_INIT 0
