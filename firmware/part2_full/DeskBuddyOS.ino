#include <Preferences.h>
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <time.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "Config.h"
#include "Hardware.h"
#include "FaceEngine.h"
#include "DoomSprites.h"
#include "Apps.h"

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
KeychainLED led;
MotionSensor imu;
SpeakerAudio speaker;

DinoGameApp dinoApp;
SpinMatchApp spinApp;
FocusTimerApp focusApp;
SandTimerApp sandApp;
DeskLevelApp levelApp;
AlarmApp alarmApp;
StopwatchApp stopwatchApp;
FlappyBirdApp flappyApp;
MiniDoomApp doomApp;
SuperMarioApp marioApp;

// ================== OS STATES ==================
enum OSState {
  STATE_FACE,
  STATE_MENU,
  STATE_DINO,
  STATE_SPIN,
  STATE_FOCUS,
  STATE_SAND,
  STATE_LEVEL,
  STATE_ALARM,
  STATE_STOPWATCH,
  STATE_FLAPPY,
  STATE_DOOM,
  STATE_MARIO
};

OSState currentState = STATE_FACE;

const char* MENU_ITEMS[] = {
  "Dino Run",
  "Flappy Bird",
  "Mini DOOM",
  "Super Mario",
  "Spin Match",
  "Focus Timer",
  "Sand Timer",
  "Desk Level",
  "Alarm",
  "Stopwatch",
  "Back to Eyes"
};
const int MENU_COUNT = 11;
int menuIndex = 0;

// ================== WIFI & CLOCK STATE ==================
bool timeSynced = false;
char timeBuf[6] = "--:--";
int lastTriggeredMinute = -1;

// ================== EYES & EXPRESSION STATE ==================
bool isSleeping = false;
bool isBlinking = false;
int idleLookX = 0;

unsigned long happyUntil = 0;
unsigned long lovedUntil = 0;
unsigned long shockedUntil = 0;
unsigned long lastBlinkTime = 0;
unsigned long lastLookTime = 0;

// ================== IMU CALIBRATION STATE ==================
float imuZeroAx = 0.0f;
float imuZeroAy = 0.0f;
bool imuCalibrated = false;

void calibrateImuAtStart(float ax, float ay, bool ok) {
  if (!ok) {
    imuZeroAx = 0.0f;
    imuZeroAy = 0.0f;
    imuCalibrated = false;
    return;
  }
  imuZeroAx = ax;
  imuZeroAy = ay;
  imuCalibrated = true;
}

// ================== MARIO CLICK GESTURE STATE ==================
unsigned long marioLastClickMs = 0;
const unsigned long MARIO_DOUBLE_CLICK_MS = 220;

void startMarioGame(unsigned long now) {
  marioLastClickMs = 0;
  calibrateImuAtStart(imu.ax, imu.ay, imu.available);
  marioApp.reset(now, imu.ax, imu.ay, imu.az, imu.available);
}

// ================== DOOM SHOTGUN SFX (PUNCH + NOISE TAIL + PUMP) ==================
#ifndef DOOM_BUZZER_PIN
  #if defined(PIN_SPEAKER)
    #define DOOM_BUZZER_PIN PIN_SPEAKER
  #elif defined(SPEAKER_PIN)
    #define DOOM_BUZZER_PIN SPEAKER_PIN
  #elif defined(BUZZER_PIN)
    #define DOOM_BUZZER_PIN BUZZER_PIN
  #else
    #define DOOM_BUZZER_PIN 25
  #endif
#endif

static inline void doomPlayTone(uint16_t freq, uint16_t durMs) {
  tone(DOOM_BUZZER_PIN, freq, durMs);
}

struct DoomShotSfx {
  bool active = false;
  uint8_t step = 0;
  unsigned long nextMs = 0;

  static const uint16_t kTailFreqs[12];

  void trigger(unsigned long now) {
    active = true;
    step = 0;
    nextMs = now;
  }

  void update(unsigned long now) {
    if (!active || now < nextMs) return;

    if (step == 0) {
      doomPlayTone(125, 30);
      nextMs = now + 14;
      step = 1;
    } else if (step == 1) {
      doomPlayTone(2350, 14);
      nextMs = now + 10;
      step = 2;
    } else if (step >= 2 && step < 14) {
      uint8_t i = step - 2;
      uint16_t dur = (i < 5) ? 9 : 13;
      doomPlayTone(kTailFreqs[i], dur);
      nextMs = now + (dur - 2);
      step++;
      if (step == 14) nextMs = now + 95;
    } else if (step == 14) {
      doomPlayTone(620, 20);
      nextMs = now + 65;
      step = 15;
    } else {
      doomPlayTone(880, 24);
      active = false;
    }
  }
};

const uint16_t DoomShotSfx::kTailFreqs[12] = {
  1680, 640, 2120, 360, 1290, 780, 250, 990, 420, 610, 210, 155
};

DoomShotSfx doomShotSfx;

// ================== IMU FLIP HELPER ==================
float getSandFlipReading() {
  float raw = 0.0f;
#if FLIP_AXIS_INDEX == 0
  raw = imu.ax;
#elif FLIP_AXIS_INDEX == 1
  raw = imu.ay;
#else
  raw = imu.az;
#endif
  return raw * (float)FLIP_AXIS_SIGN;
}

// ================== WIFI & NTP HELPERS ==================
void initWiFiAndNTP() {
  if (strcmp(WIFI_SSID, "Your_WiFi_Name") == 0) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(UTC_OFFSET_SEC, 0, NTP_SERVER_1, NTP_SERVER_2);
}

void updateClockAndAlarm(unsigned long now) {
  static unsigned long lastClockCheck = 0;
  if (now - lastClockCheck < 1000) return;
  lastClockCheck = now;

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    timeSynced = true;
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);

    if (alarmApp.enabled &&
        timeinfo.tm_hour == alarmApp.hour &&
        timeinfo.tm_min == alarmApp.minute &&
        lastTriggeredMinute != timeinfo.tm_min) {
      lastTriggeredMinute = timeinfo.tm_min;
      isSleeping = false;
      currentState = STATE_FACE;
      shockedUntil = now + 5000;
      led.triggerRedStrobe(5000);
      speaker.alert(now);
    }
  }
}

// ================== RENDER EYES HOME SCREEN ==================
void renderFaceHome(unsigned long now) {
  int tiltX = imu.available ? constrain((int)(imu.ay * 1.2), -5, 5) : 0;
  int tiltY = imu.available ? constrain((int)(-imu.ax * 0.8), -3, 3) : 0;
  int totalLookX = constrain(idleLookX + tiltX, -6, 6);

  if (isSleeping) {
    drawCenteredEyePair(display, true, 0, 0, EXPR_SLEEPY);
  } else if (now < shockedUntil) {
    drawCenteredEyePair(display, isBlinking, 0, 0, EXPR_SHOCKED);
  } else if (now < lovedUntil) {
    drawCenteredEyePair(display, isBlinking, totalLookX, 0, EXPR_LOVED);
  } else if (now < happyUntil) {
    drawCenteredEyePair(display, false, totalLookX, tiltY, EXPR_HAPPY);
  } else {
    drawCenteredEyePair(display, isBlinking, totalLookX, tiltY, EXPR_NORMAL);
  }
}

void renderMenuScreen() {
  display.clearDisplay();
  char badge[8];
  snprintf(badge, sizeof(badge), "%d/%d", menuIndex + 1, MENU_COUNT);
  drawYellowHeader(display, "APPS", badge);

  const int visible = 4;
  const int itemH = 11;
  int scrollOffset = constrain(menuIndex - visible + 1, 0, MENU_COUNT - visible);

  for (int i = 0; i < visible; i++) {
    int idx = scrollOffset + i;
    if (idx >= MENU_COUNT) break;
    int y = 18 + (i * itemH);
    if (idx == menuIndex) {
      display.fillRect(4, y, 120, itemH - 1, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(10, y + 1);
      display.print(MENU_ITEMS[idx]);
      display.setTextColor(SSD1306_WHITE);
    } else {
      display.setCursor(10, y + 1);
      display.print(MENU_ITEMS[idx]);
    }
  }
}

// ================== SETUP ==================
void setup() {
  led.begin();
  speaker.begin();
  delay(450);
  Serial.begin(115200);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 failed");
    while (true);
  }
  display.cp437(true);

  imu.begin();
  for (int i = 0; i < 8; i++) {
    imu.update(millis());
    delay(10);
  }
  calibrateImuAtStart(imu.ax, imu.ay, imu.available);

  initWiFiAndNTP();

  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_BTN, INPUT_PULLUP);
  delay(20);

  _encState = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), _onEncoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), _onEncoderISR, CHANGE);

  unsigned long bootMs = millis();
  drawCenteredEyePair(display, false, 0, 0, EXPR_LOVED);
  display.display();
  led.triggerRedPulse(300);
  speaker.bootChime(bootMs);

  while (millis() - bootMs < 900) {
    speaker.update(millis());
    delay(5);
  }
}

// ================== MAIN LOOP ==================
void loop() {
  unsigned long now = millis();
  speaker.update(now);
  doomShotSfx.update(now);
  updateClockAndAlarm(now);

  if (focusApp.update(now)) {
    currentState = STATE_FACE;
    happyUntil = now + 4000;
    led.triggerColorShow(4000);
    speaker.alert(now);
  }

  if (sandApp.update(now)) {
    currentState = STATE_FACE;
    happyUntil = now + 4000;
    led.triggerColorShow(4000);
    speaker.alert(now);
  }

  // 1. Update IMU (Shake -> Shocked eyes + Multi-color LED)
  int motionEvent = imu.update(now);
  if (motionEvent == 3 && !isSleeping) {
    shockedUntil = now + 2200;
    led.triggerColorShow(3500);
    speaker.alert(now);
  }

  // Detect physical flip while in Sand Timer
  if (currentState == STATE_SAND && imu.available) {
    static bool wasInverted = false;
    static unsigned long lastFlipMs = 0;

    float reading = getSandFlipReading();
    float threshold = (fabs(reading) > 3.0f) ? 2.5f : 0.25f;
    bool nowInverted = (reading < -threshold);

    if (nowInverted != wasInverted && (now - lastFlipMs > 500)) {
      wasInverted = nowInverted;
      lastFlipMs = now;
      sandApp.flip(now);
      led.triggerRedPulse(150);
      speaker.flipSound(now);
    }
  }

  // 2. Handle Rotary Encoder
  int rot = readEncoderStep();
  if (rot != 0) {
    if (isSleeping) {
      isSleeping = false;
      led.triggerRedPulse(200);
      speaker.select(now);
    } else if (currentState == STATE_FACE) {
      lovedUntil = now + 2000;
      led.triggerRedPulse(150);
      speaker.petHappy(now);
    } else if (currentState == STATE_MENU) {
      menuIndex = (menuIndex + rot + MENU_COUNT) % MENU_COUNT;
      led.triggerRedPulse(60);
      speaker.tick(now);
    } else if (currentState == STATE_DINO) {
      if (!dinoApp.gameOver) {
        dinoApp.jump(led);
        speaker.bounce(now);
      }
    } else if (currentState == STATE_FLAPPY) {
      if (!flappyApp.gameOver) {
        flappyApp.flap();
        speaker.bounce(now);
      }
    } else if (currentState == STATE_DOOM) {
      doomApp.turn(rot);
      speaker.tick(now);
    } else if (currentState == STATE_MARIO) {
      marioApp.handleEncoder(rot);
      speaker.tick(now);
    } else if (currentState == STATE_SPIN) {
      spinApp.handleEncoder(rot);
      speaker.tick(now);
    } else if (currentState == STATE_FOCUS) {
      focusApp.handleEncoder(rot);
      speaker.tick(now);
    } else if (currentState == STATE_SAND) {
      sandApp.handleEncoder(rot);
      speaker.tick(now);
    } else if (currentState == STATE_ALARM) {
      alarmApp.handleEncoder(rot);
      speaker.tick(now);
    }
  }

  // 3. Handle Push Button (Short Press vs Long Press + Instant LED Sync)
  static bool btnDown = false;
  static unsigned long btnDownTime = 0;
  static bool longHandled = false;
  bool rawPressed = (digitalRead(PIN_BTN) == LOW);

  if (rawPressed && !btnDown) {
    btnDown = true;
    btnDownTime = now;
    longHandled = false;
    digitalWrite(LED_PIN, HIGH);

    if (currentState == STATE_DINO && !dinoApp.gameOver) {
      dinoApp.jump(led);
      speaker.bounce(now);
    } else if (currentState == STATE_FLAPPY && !flappyApp.gameOver) {
      flappyApp.flap();
      speaker.bounce(now);
    } else if (currentState == STATE_DOOM && !doomApp.gameOver && !doomApp.victory) {
      int shot = doomApp.fire(now);
      if (shot == 3) {
        speaker.select(now);
      } else if (shot == 2 || shot == 1) {
        doomShotSfx.trigger(now);
      } else if (doomApp.ammo <= 0) {
        doomPlayTone(420, 12);
      }
    }
  }
  else if (rawPressed && btnDown && !longHandled && (now - btnDownTime >= LONG_PRESS_MS)) {
    longHandled = true;
    marioLastClickMs = 0;
    led.triggerRedPulse(250);
    speaker.back(now);

    if (currentState == STATE_FACE) {
      isSleeping = !isSleeping;
    } else if (currentState == STATE_MENU) {
      currentState = STATE_FACE;
    } else {
      currentState = STATE_MENU;
    }
  }
  else if (!rawPressed && btnDown) {
    btnDown = false;
    if (!longHandled && (now - btnDownTime > 30)) {
      if (isSleeping) {
        isSleeping = false;
        led.triggerRedPulse(200);
        speaker.select(now);
      } else if (currentState == STATE_FACE) {
        currentState = STATE_MENU;
        menuIndex = 0;
        led.triggerRedPulse(150);
        speaker.select(now);
      }
      else if (currentState == STATE_MENU) {
        const char* sel = MENU_ITEMS[menuIndex];
        led.triggerRedPulse(200);
        speaker.select(now);

        if (strcmp(sel, "Dino Run") == 0) {
          dinoApp.reset(led);
          currentState = STATE_DINO;
        } else if (strcmp(sel, "Flappy Bird") == 0) {
          flappyApp.reset();
          currentState = STATE_FLAPPY;
        } else if (strcmp(sel, "Mini DOOM") == 0) {
          doomApp.reset(now, imu.ax, imu.ay, imu.available);
          currentState = STATE_DOOM;
          led.triggerRedPulse(180);
          speaker.doomIntro(now);
        } else if (strcmp(sel, "Super Mario") == 0) {
          startMarioGame(now);
          currentState = STATE_MARIO;
        } else if (strcmp(sel, "Spin Match") == 0) {
          spinApp.start();
          currentState = STATE_SPIN;
        } else if (strcmp(sel, "Focus Timer") == 0) {
          currentState = STATE_FOCUS;
        } else if (strcmp(sel, "Sand Timer") == 0) {
          currentState = STATE_SAND;
        } else if (strcmp(sel, "Desk Level") == 0) {
          levelApp.zero(imu.ax, imu.ay, imu.az, imu.available);
          currentState = STATE_LEVEL;
        } else if (strcmp(sel, "Alarm") == 0) {
          currentState = STATE_ALARM;
        } else if (strcmp(sel, "Stopwatch") == 0) {
          currentState = STATE_STOPWATCH;
        } else if (strcmp(sel, "Back to Eyes") == 0) {
          happyUntil = now + 1200;
          currentState = STATE_FACE;
        }
      }
      else if (currentState == STATE_DINO) {
        if (dinoApp.gameOver) {
          dinoApp.reset(led);
          speaker.select(now);
        }
      }
      else if (currentState == STATE_FLAPPY) {
        if (flappyApp.gameOver) {
          flappyApp.reset();
          speaker.select(now);
        }
      }
      else if (currentState == STATE_DOOM) {
        if (doomApp.gameOver || doomApp.victory) {
          doomApp.reset(now, imu.ax, imu.ay, imu.available);
          speaker.select(now);
        }
      }
      else if (currentState == STATE_MARIO) {
        if (marioApp.gameOver || marioApp.stageCleared) {
          startMarioGame(now);
          led.triggerRedPulse(150);
          speaker.select(now);
        } else {
          if (marioLastClickMs > 0 && (now - marioLastClickMs <= MARIO_DOUBLE_CLICK_MS)) {
            marioLastClickMs = 0;
            marioApp.shootFireball(now);
          } else {
            marioLastClickMs = now;
            marioApp.jump();
          }
        }
      }
      else if (currentState == STATE_SPIN) {
        if (spinApp.isActive) {
          bool prevActive = spinApp.isActive;
          spinApp.checkResult(led);
          if (prevActive && !spinApp.isActive) {
            speaker.score(now);
          } else {
            speaker.bounce(now);
          }
        } else {
          speaker.back(now);
          currentState = STATE_MENU;
        }
      }
      else if (currentState == STATE_FOCUS) {
        focusApp.toggle();
        led.triggerRedPulse(150);
        speaker.select(now);
      }
      else if (currentState == STATE_SAND) {
        sandApp.toggle(now);
        led.triggerRedPulse(150);
        speaker.select(now);
      }
      else if (currentState == STATE_LEVEL) {
        levelApp.zero(imu.ax, imu.ay, imu.az, imu.available);
        led.triggerRedPulse(150);
        speaker.select(now);
      }
      else if (currentState == STATE_ALARM) {
        alarmApp.toggle();
        led.triggerRedPulse(150);
        speaker.select(now);
      }
      else if (currentState == STATE_STOPWATCH) {
        stopwatchApp.toggle();
        led.triggerRedPulse(150);
        speaker.select(now);
      }
    }
  }

  led.update(now, btnDown && !longHandled && currentState != STATE_DINO);

  // 4. Eye Blink & Random Gaze Timers
  if (now - lastLookTime > 3200) {
    lastLookTime = now;
    int dirs[4] = {-3, 0, 0, 3};
    idleLookX = dirs[random(0, 4)];
  }

  if (!isBlinking && (now - lastBlinkTime > 2600)) {
    isBlinking = true;
    lastBlinkTime = now;
  } else if (isBlinking && (now - lastBlinkTime > 150)) {
    isBlinking = false;
  }

  // 5. Render Active Screen (~30 FPS)
  static unsigned long lastFrameTime = 0;
  static int frameCounter = 0;

  if (now - lastFrameTime >= 33) {
    lastFrameTime = now;
    frameCounter++;
    display.clearDisplay();

    switch (currentState) {
      case STATE_FACE:      renderFaceHome(now); break;
      case STATE_MENU:      renderMenuScreen(); break;
      case STATE_DINO: {
        bool wasOver = dinoApp.gameOver;
        int prevScore = dinoApp.score;
        dinoApp.updateAndRender(display, led, frameCounter);
        if (!wasOver && dinoApp.gameOver) {
          speaker.gameOver(now);
        } else if (!dinoApp.gameOver && dinoApp.score > prevScore && (dinoApp.score % 10 == 0)) {
          speaker.score(now);
        }
        break;
      }
      case STATE_FLAPPY: {
        bool wasOver = flappyApp.gameOver;
        int prevScore = flappyApp.score;
        flappyApp.stepPhysics(now);
        flappyApp.render(display, frameCounter);
        if (!wasOver && flappyApp.gameOver) {
          speaker.gameOver(now);
        } else if (!flappyApp.gameOver && flappyApp.score > prevScore) {
          speaker.score(now);
        }
        break;
      }
      case STATE_DOOM: {
        bool wasOver = doomApp.gameOver;
        int doomEvt = doomApp.update(now, imu.ax, imu.ay, imu.available);
        doomApp.render(display, now);
        if (!wasOver && doomApp.gameOver) {
          speaker.gameOver(now);
        } else if (doomEvt == 1 && !doomApp.gameOver) {
          speaker.alert(now);
        } else if (doomEvt == 2) {
          speaker.doomPickupSfx(now, doomApp.lastPickupWasHealth);
        }
        break;
      }
      case STATE_MARIO: {
        marioApp.update(now, imu.ax, imu.ay, imu.az, imu.available);
        marioApp.render(display, now);
        uint8_t mEv = marioApp.consumeSoundEvent();
        if (mEv == 1) speaker.marioJump(now);
        else if (mEv == 2) speaker.marioCoin(now);
        else if (mEv == 3) speaker.marioStomp(now);
        else if (mEv == 4) speaker.marioDie(now);
        else if (mEv == 5) speaker.marioFireball(now);
        else if (mEv == 6) speaker.marioPowerup(now);
        break;
      }
      case STATE_SPIN:      spinApp.render(display, led); break;
      case STATE_FOCUS:     focusApp.render(display); break;
      case STATE_SAND:      sandApp.render(display, now); break;
      case STATE_LEVEL:     levelApp.render(display, imu.ax, imu.ay, imu.az); break;
      case STATE_ALARM:     alarmApp.render(display); break;
      case STATE_STOPWATCH: stopwatchApp.render(display); break;
    }

    display.display();
  }
}