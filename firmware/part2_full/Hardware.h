#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "Config.h"

// ================== QUADRATURE ENCODER (Debounced Gray-Code Table) ==================
volatile int _encDelta = 0;
volatile uint8_t _encState = 0;
volatile uint32_t _encLastEdgeUs = 0;

const int8_t _ENC_TABLE[16] = {
   0,  1, -1,  0,
  -1,  0,  0,  1,
   1,  0,  0, -1,
   0, -1,  1,  0
};

void IRAM_ATTR _onEncoderISR() {
  uint32_t nowUs = micros();
  if ((uint32_t)(nowUs - _encLastEdgeUs) < ENC_DEBOUNCE_US) {
    return;
  }

  uint8_t currAB = (uint8_t)((digitalRead(PIN_ENC_A) ? 1 : 0) << 1) |
                   (uint8_t)(digitalRead(PIN_ENC_B) ? 1 : 0);
  if (currAB == _encState) {
    return;
  }

  uint8_t idx = (uint8_t)((_encState << 2) | currAB);
  int8_t d = _ENC_TABLE[idx];
  _encState = currAB;
  _encLastEdgeUs = nowUs;
  if (d != 0) {
    _encDelta += d;
  }
}

int readEncoderStep() {
  static unsigned long lastStepMs = 0;
  unsigned long nowMs = millis();

  if ((nowMs - lastStepMs) < ENC_DETENT_COOLDOWN_MS) {
    return 0;
  }

  noInterrupts();
  int step = 0;
  if (_encDelta >= ENC_STEPS_PER_DETENT) {
    _encDelta -= ENC_STEPS_PER_DETENT;
    step = 1;
    lastStepMs = nowMs;
  } else if (_encDelta <= -ENC_STEPS_PER_DETENT) {
    _encDelta += ENC_STEPS_PER_DETENT;
    step = -1;
    lastStepMs = nowMs;
  }
  interrupts();

  if (step != 0 && ENC_REVERSE) {
    step = -step;
  }
  return step;
}

// ================== 2-WIRE KEYCHAIN LED CONTROLLER ==================
enum LedEffect {
  LED_OFF,
  LED_RED_PULSE,    // Short pulse: cuts off before internal chip leaves Red
  LED_RED_STROBE,   // Rapid 90ms power-cycles: traps internal chip in pure Red
  LED_COLOR_SHOW    // Continuous hold: enters built-in Blue / multi-color blink cycle
};

class KeychainLED {
public:
  LedEffect mode = LED_OFF;
  unsigned long endTime = 0;
  unsigned long lastStrobe = 0;
  bool strobeOn = false;

  void begin() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
  }

  void triggerRedPulse(unsigned long ms = 220) {
    if (mode == LED_RED_STROBE || mode == LED_COLOR_SHOW) return;
    mode = LED_RED_PULSE;
    endTime = millis() + ms;
    digitalWrite(LED_PIN, HIGH);
  }

  void triggerRedStrobe(unsigned long ms = 2500) {
    mode = LED_RED_STROBE;
    endTime = millis() + ms;
    lastStrobe = millis();
    strobeOn = true;
    digitalWrite(LED_PIN, HIGH);
  }

  void triggerColorShow(unsigned long ms = 4000) {
    mode = LED_COLOR_SHOW;
    endTime = millis() + ms;
    digitalWrite(LED_PIN, HIGH);
  }

  void update(unsigned long now, bool btnHeld) {
    // Immediate zero-lag sync while button is pressed
    if (btnHeld && mode != LED_RED_STROBE && mode != LED_COLOR_SHOW) {
      digitalWrite(LED_PIN, HIGH);
      return;
    }

    if (mode == LED_OFF) {
      digitalWrite(LED_PIN, LOW);
    } else if (mode == LED_RED_PULSE || mode == LED_COLOR_SHOW) {
      if (now >= endTime) {
        mode = LED_OFF;
        digitalWrite(LED_PIN, LOW);
      } else {
        digitalWrite(LED_PIN, HIGH);
      }
    } else if (mode == LED_RED_STROBE) {
      if (now >= endTime) {
        mode = LED_OFF;
        digitalWrite(LED_PIN, LOW);
      } else if (now - lastStrobe >= 90) {
        lastStrobe = now;
        strobeOn = !strobeOn;
        digitalWrite(LED_PIN, strobeOn ? HIGH : LOW);
      }
    }
  }
};

// ================== MPU6050 MOTION & STEP ENGINE ==================
class MotionSensor {
public:
  Adafruit_MPU6050 mpu;
  bool available = false;
  float gravity = 9.80665;
  float ax = 0, ay = 0, az = 9.8;
  float sampleBuf[15] = {0};
  int sampleIdx = 0;
  bool peakDetected = false;
  unsigned long lastStepTime = 0;
  unsigned long lastShakeTime = 0;
  int stepCandidates = 0;

  bool begin() {
    available = mpu.begin(0x68, &Wire);
    if (available) {
      mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
      mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    }
    return available;
  }

  // Returns: 0 = none, 1 = step detected, 2 = gentle pet/tilt, 3 = violent shake
  int update(unsigned long now) {
    if (!available) return 0;

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    ax = a.acceleration.x;
    ay = a.acceleration.y;
    az = a.acceleration.z;

    float rawMag = sqrt(ax * ax + ay * ay + az * az);
    gravity = (0.85f * gravity) + (0.15f * rawMag);
    float dynAccel = fabs(rawMag - gravity);

    // 1. Violent shake detection (from main.py)
    if (rawMag > 24.0f || dynAccel > 14.5f) {
      if (now - lastShakeTime > 500) {
        lastShakeTime = now;
        return 3;
      }
    }

    // 2. Step detection buffer (from main.py)
    sampleBuf[sampleIdx] = dynAccel;
    sampleIdx = (sampleIdx + 1) % 15;

    float maxV = sampleBuf[0], minV = sampleBuf[0];
    for (int i = 1; i < 15; i++) {
      if (sampleBuf[i] > maxV) maxV = sampleBuf[i];
      if (sampleBuf[i] < minV) minV = sampleBuf[i];
    }

    float thresh = (maxV + minV) * 0.5f;
    float amp = maxV - minV;
    unsigned long dt = now - lastStepTime;

    if (dynAccel > thresh && amp > 1.8f) {
      if (!peakDetected) {
        peakDetected = true;
        if (dt > 260 && dt < 950) {
          stepCandidates++;
          lastStepTime = now;
          if (stepCandidates >= 2) return 1;
        } else if (dt >= 950) {
          stepCandidates = 1;
          lastStepTime = now;
        }
      }
    } else if (dynAccel < thresh) {
      peakDetected = false;
    }

    // 3. Gentle lift/motion
    if (dynAccel > 7.5f && dynAccel <= 14.5f) {
      return 2;
    }

    return 0;
  }
};

class SpeakerAudio {
public:
  struct ToneStep {
    uint16_t freq;
    uint16_t durMs;
    uint16_t gapMs;
  };

  bool muted = false;

private:
  static const int MAX_SEQ = 24;
  ToneStep seq[MAX_SEQ];
  int seqLen = 0;
  int idx = 0;
  bool inTone = false;
  unsigned long stepStartMs = 0;

  void hwTone(uint16_t freq, uint16_t ms) {
    if (muted || freq == 0) {
      hwStop();
      return;
    }
    tone(PIN_SPEAKER, freq, ms);
  }

  void hwStop() {
    noTone(PIN_SPEAKER);
    digitalWrite(PIN_SPEAKER, LOW);
  }

  void playPcSpeakerBytes(const uint8_t* data, uint8_t len, unsigned long now, uint16_t stepMs = 10) {
    if (muted || data == nullptr || len == 0) return;

    ToneStep out[MAX_SEQ];
    int outCount = 0;
    uint16_t curFreq = 0;
    uint16_t curDur = 0;

    for (uint8_t i = 0; i < len; i++) {
      uint8_t divByte = data[i];
      uint16_t freq = 0;
      if (divByte > 0) {
        uint32_t rawFreq = 1192030UL / (60UL * (uint32_t)divByte);
        freq = (uint16_t)constrain(rawFreq, 240UL, 3200UL);
      }

      if (i == 0) {
        curFreq = freq;
        curDur = stepMs;
      } else if (freq == curFreq && (curDur + stepMs) <= 220) {
        curDur += stepMs;
      } else {
        if (outCount < MAX_SEQ) {
          out[outCount++] = { curFreq, curDur, 0 };
        }
        curFreq = freq;
        curDur = stepMs;
      }
    }

    if (outCount < MAX_SEQ && curDur > 0) {
      out[outCount++] = { curFreq, curDur, 0 };
    }

    playSequence(out, outCount, now);
  }

public:
  void begin() {
    pinMode(PIN_SPEAKER, OUTPUT);
    digitalWrite(PIN_SPEAKER, LOW);
    hwStop();
  }

  void playSequence(const ToneStep* steps, int count, unsigned long now) {
    if (muted || count <= 0) return;
    seqLen = min(count, MAX_SEQ);
    for (int i = 0; i < seqLen; i++) {
      seq[i] = steps[i];
    }
    idx = 0;
    inTone = true;
    stepStartMs = now;
    hwTone(seq[0].freq, seq[0].durMs);
  }

  void update(unsigned long now) {
    if (muted || seqLen == 0) {
      if (inTone) {
        inTone = false;
        seqLen = 0;
        hwStop();
      }
      return;
    }

    ToneStep cur = seq[idx];
    if (inTone) {
      if (now - stepStartMs >= cur.durMs) {
        inTone = false;
        stepStartMs = now;
        hwStop();
      }
    } else {
      if (now - stepStartMs >= cur.gapMs) {
        idx++;
        if (idx >= seqLen) {
          seqLen = 0;
          inTone = false;
          hwStop();
        } else {
          inTone = true;
          stepStartMs = now;
          hwTone(seq[idx].freq, seq[idx].durMs);
        }
      }
    }
  }

  void bootChime(unsigned long now) {
    static const ToneStep s[] = {
      {1047, 120, 40}, {1319, 120, 40}, {1568, 120, 40}, {2093, 260, 40},
      {1800, 70, 40},  {1800, 70, 0}
    };
    playSequence(s, 6, now);
  }

  // Retro E1-E1-E1-C1 DOOM intro riff (octave-shifted for small speaker clarity)
  void doomIntro(unsigned long now) {
    static const ToneStep s[] = {
      {330, 85, 30}, {330, 85, 30}, {330, 85, 30}, {262, 130, 35},
      {330, 85, 30}, {392, 85, 30}, {330, 170, 0}
    };
    playSequence(s, 7, now);
  }

  void doomShootSfx(unsigned long now) {
    static const uint8_t snd[] = {
      0x10, 0x10, 0x10, 0x6e, 0x2a, 0x20, 0x28, 0x28, 0x9b, 0x28, 0x20, 0x20, 0x21, 0x57,
      0x20, 0x20, 0x20, 0x67, 0x20, 0x20, 0x29, 0x20, 0x73, 0x20, 0x20, 0x20, 0x89
    };
    playPcSpeakerBytes(snd, (uint8_t)sizeof(snd), now, 9);
  }

  void doomWallHitSfx(unsigned long now) {
    static const uint8_t snd[] = { 0x83, 0x83, 0x82, 0x8e, 0x8a, 0x89, 0x86, 0x84 };
    playPcSpeakerBytes(snd, (uint8_t)sizeof(snd), now, 12);
  }

  void doomPickupSfx(unsigned long now, bool isHealth) {
    static const uint8_t medkitSnd[] = {
      0x55, 0x20, 0x3a, 0x3a, 0x3a, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x33, 0x33, 0x33, 0x33,
      0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x26, 0x26, 0x26, 0x20, 0x20, 0x20, 0x20,
      0x20, 0x20, 0x20, 0x16, 0x16, 0x16, 0x16, 0x16, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
      0x20, 0x16, 0x16, 0x16, 0x16, 0x16, 0x16, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
      0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15
    };
    static const uint8_t keySnd[] = {
      0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24,
      0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x24, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x37, 0x37,
      0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x20, 0x20, 0x20, 0x20, 0x37, 0x37, 0x37, 0x37,
      0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x20, 0x20, 0x20, 0x20, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37,
      0x37, 0x37, 0x37, 0x37, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19,
      0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19
    };
    if (isHealth) {
      playPcSpeakerBytes(medkitSnd, (uint8_t)sizeof(medkitSnd), now, 8);
    } else {
      playPcSpeakerBytes(keySnd, (uint8_t)sizeof(keySnd), now, 8);
    }
  }

  void tick(unsigned long now) {
    static const ToneStep s[] = {{1319, 25, 0}};
    playSequence(s, 1, now);
  }

  void select(unsigned long now) {
    static const ToneStep s[] = {{1568, 60, 30}, {2093, 90, 0}};
    playSequence(s, 2, now);
  }

  void back(unsigned long now) {
    static const ToneStep s[] = {{1319, 60, 30}, {1047, 85, 0}};
    playSequence(s, 2, now);
  }

  void alert(unsigned long now) {
    static const ToneStep s[] = {{1800, 70, 40}, {1800, 70, 40}, {2093, 140, 0}};
    playSequence(s, 3, now);
  }

  void score(unsigned long now) {
    static const ToneStep s[] = {{1319, 60, 25}, {2093, 100, 0}};
    playSequence(s, 2, now);
  }

  void bounce(unsigned long now) {
    static const ToneStep s[] = {{1047, 35, 0}};
    playSequence(s, 1, now);
  }

  void gunShot(unsigned long now) {
    static const ToneStep s[] = {
      {2400, 10, 0},
      {1150, 14, 4},
      {620,  16, 0}
    };
    playSequence(s, 3, now);
  }

  void gameOver(unsigned long now) {
    static const ToneStep s[] = {{1568, 90, 35}, {1319, 90, 35}, {1047, 180, 0}};
    playSequence(s, 3, now);
  }

  void flipSound(unsigned long now) {
    static const ToneStep s[] = {{1047, 50, 30}, {1568, 80, 0}};
    playSequence(s, 2, now);
  }

  void petHappy(unsigned long now) {
    static const ToneStep s[] = {{1568, 55, 30}, {2093, 100, 0}};
    playSequence(s, 2, now);
  }

  void marioJump(unsigned long now) {
    static const ToneStep s[] = {
      {523, 35, 10}, {659, 35, 10}, {784, 45, 10}, {1047, 70, 0}
    };
    playSequence(s, 4, now);
  }

  void marioCoin(unsigned long now) {
    static const ToneStep s[] = {
      {988, 45, 15}, {1319, 110, 0}
    };
    playSequence(s, 2, now);
  }

  void marioStomp(unsigned long now) {
    static const ToneStep s[] = {
      {784, 30, 10}, {392, 55, 0}
    };
    playSequence(s, 2, now);
  }

  void marioDie(unsigned long now) {
    static const ToneStep s[] = {
      {659, 75, 25}, {587, 75, 25}, {494, 75, 25}, {392, 160, 0}
    };
    playSequence(s, 4, now);
  }

  void marioFireball(unsigned long now) {
    static const ToneStep s[] = {
      {1200, 20, 8}, {880, 25, 0}
    };
    playSequence(s, 2, now);
  }

  void marioPowerup(unsigned long now) {
    static const ToneStep s[] = {
      {523, 40, 15}, {659, 40, 15}, {784, 40, 15}, {1047, 45, 15}, {1319, 95, 0}
    };
    playSequence(s, 5, now);
  }
};