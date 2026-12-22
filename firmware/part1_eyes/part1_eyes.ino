#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

#include "Part1_Config.h"
#include "FaceEngine.h"

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
Adafruit_MPU6050 mpu;
bool imuOk = false;

bool isSleeping = false;
bool isBlinking = false;
unsigned long lastBlinkMs = 0;
unsigned long blinkDurationMs = 150;
unsigned long shockedUntilMs = 0;
unsigned long lastShakeMs = 0;
float gravityFilt = 9.80665f;

bool btnDown = false;
bool longPressHandled = false;
unsigned long btnDownMs = 0;

void updateImuShake(unsigned long now) {
  if (!imuOk) return;
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float mag = sqrtf(a.acceleration.x * a.acceleration.x +
                    a.acceleration.y * a.acceleration.y +
                    a.acceleration.z * a.acceleration.z);
  gravityFilt = 0.85f * gravityFilt + 0.15f * mag;
  float dynAccel = fabsf(mag - gravityFilt);
  if ((mag > 24.0f || dynAccel > 14.5f) && (now - lastShakeMs > 600)) {
    lastShakeMs = now;
    if (!isSleeping) shockedUntilMs = now + 2200;
  }
}

void updateBlink(unsigned long now) {
  if (isSleeping) { isBlinking = false; return; }
  if (!isBlinking && (now - lastBlinkMs > 2600)) {
    isBlinking = true; lastBlinkMs = now;
  } else if (isBlinking && (now - lastBlinkMs > blinkDurationMs)) {
    isBlinking = false; lastBlinkMs = now;
  }
}

void handleButton(unsigned long now) {
  bool pressed = (digitalRead(PIN_BTN) == LOW);
  if (pressed && !btnDown) {
    btnDown = true; longPressHandled = false; btnDownMs = now;
    digitalWrite(LED_PIN, HIGH);
  } else if (pressed && btnDown && !longPressHandled && (now - btnDownMs >= LONG_PRESS_MS)) {
    longPressHandled = true;
    isSleeping = !isSleeping;
    shockedUntilMs = 0;
  } else if (!pressed && btnDown) {
    btnDown = false;
    digitalWrite(LED_PIN, LOW);
    if (!longPressHandled && (now - btnDownMs > 30)) {
      if (isSleeping) { isSleeping = false; lastBlinkMs = now; }
      else { isBlinking = true; lastBlinkMs = now; }
    }
  }
}

void setup() {
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) while (true) delay(100);
  display.cp437(true);
  imuOk = mpu.begin(0x68, &Wire);
  if (imuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }
}

void loop() {
  unsigned long now = millis();
  handleButton(now);
  updateImuShake(now);
  updateBlink(now);
  static unsigned long lastRenderMs = 0;
  if (now - lastRenderMs >= 33) {
    lastRenderMs = now;
    EyeExpression expr = isSleeping ? EXPR_SLEEPY : ((now < shockedUntilMs) ? EXPR_SHOCKED : EXPR_NORMAL);
    drawCenteredEyePair(display, isBlinking, 0, 0, expr);
    display.display();
  }
}
