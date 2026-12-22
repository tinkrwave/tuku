#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "Config.h"
#include "Hardware.h"
#include "DoomSprites.h"

// ================== SHARED YELLOW TOP BAR (y = 0..14) ==================
void drawYellowHeader(Adafruit_SSD1306 &disp, const char* title, const char* rightBadge) {
  disp.setTextSize(1);
  disp.setTextColor(SSD1306_WHITE);
  disp.setCursor(2, 3);
  disp.print(title);

  if (rightBadge != nullptr) {
    int w = strlen(rightBadge) * 6;
    disp.setCursor(126 - w, 3);
    disp.print(rightBadge);
  }
  disp.drawFastHLine(0, HEADER_H, 128, SSD1306_WHITE);
}

// ================== APP 1: DINO RUNNER ==================
class DinoGameApp {
public:
  bool gameOver = false;
  const int groundY = 58;
  const int dinoX = 16;
  const int dinoW = 12;
  const int dinoH = 14;
  float dinoY = 44;
  float dinoVelY = 0;
  bool grounded = true;

  float cactusX = 135;
  int cactusW = 8;
  int cactusH = 13;
  float speed = 3.2;
  int score = 0;
  int highScore = 0;
  bool winCelebrated = false;

  void reset(KeychainLED &led) {
    dinoY = groundY - dinoH;
    dinoVelY = 0;
    grounded = true;
    cactusX = 135;
    cactusW = 8;
    cactusH = 13;
    speed = 3.2;
    score = 0;
    winCelebrated = false;
    gameOver = false;
    led.mode = LED_OFF;
  }

  void jump(KeychainLED &led) {
    if (grounded && !gameOver) {
      dinoVelY = -6.5;
      grounded = false;
      led.triggerRedPulse(180);
    }
  }

  void updateAndRender(Adafruit_SSD1306 &disp, KeychainLED &led, int animFrame) {
    if (!gameOver) {
      if (!grounded) {
        dinoY += dinoVelY;
        dinoVelY += 0.65;
        if (dinoY >= groundY - dinoH) {
          dinoY = groundY - dinoH;
          dinoVelY = 0;
          grounded = true;
        }
      }

      cactusX -= speed;
      if (cactusX < -cactusW) {
        cactusX = 128 + random(15, 50);
        cactusW = random(7, 11);
        cactusH = random(10, 15);
        score += 25;
        if (score > highScore) highScore = score;
        if (speed < 6.5) speed += 0.15;

        if (score >= 500 && !winCelebrated) {
          winCelebrated = true;
          led.triggerColorShow(4000); // Blue / Multi-color win show
        }
      }

      bool hitX = (dinoX + dinoW - 2 > cactusX + 1) && (dinoX + 2 < cactusX + cactusW - 1);
      bool hitY = (dinoY + dinoH - 2 > groundY - cactusH + 1);
      if (hitX && hitY) {
        gameOver = true;
        led.triggerRedStrobe(2500); // Pure Red strobe on death
      }
    }

    char badge[18];
    snprintf(badge, sizeof(badge), "HI:%03d SC:%03d", highScore, score);
    drawYellowHeader(disp, "DINO", badge);

    disp.drawFastHLine(0, groundY, 128, SSD1306_WHITE);

    int dy = (int)dinoY;
    disp.fillRect(dinoX + 4, dy, 8, 6, SSD1306_WHITE);
    disp.drawPixel(dinoX + 6, dy + 2, SSD1306_BLACK);
    disp.fillRect(dinoX + 2, dy + 6, 7, 5, SSD1306_WHITE);
    disp.fillRect(dinoX, dy + 5, 2, 4, SSD1306_WHITE);
    if (!grounded || (animFrame / 2) % 2 == 0) {
      disp.fillRect(dinoX + 3, dy + 11, 2, 3, SSD1306_WHITE);
      disp.fillRect(dinoX + 7, dy + 11, 2, 2, SSD1306_WHITE);
    } else {
      disp.fillRect(dinoX + 3, dy + 11, 2, 2, SSD1306_WHITE);
      disp.fillRect(dinoX + 7, dy + 11, 2, 3, SSD1306_WHITE);
    }

    int cx = (int)cactusX;
    int topY = groundY - cactusH;
    disp.fillRect(cx + 2, topY, cactusW - 4, cactusH, SSD1306_WHITE);
    disp.fillRect(cx, topY + 4, 2, 5, SSD1306_WHITE);
    disp.fillRect(cx + cactusW - 2, topY + 3, 2, 5, SSD1306_WHITE);

    if (gameOver) {
      disp.fillRect(22, 24, 84, 24, SSD1306_BLACK);
      disp.drawRect(22, 24, 84, 24, SSD1306_WHITE);
      disp.setCursor(37, 28);
      disp.print("GAME OVER");
      disp.setCursor(31, 38);
      disp.print("[CLICK: PLAY]");
    }
  }
};

// ================== APP 2: SPIN MATCH ==================
class SpinMatchApp {
public:
  int target = 10;
  int current = 0;
  unsigned long startTime = 0;
  const int durationSec = 6;
  bool isActive = false;
  bool showResult = false;
  bool won = false;

  void start() {
    target = random(1, 16);
    current = 0;
    startTime = millis();
    isActive = true;
    showResult = false;
  }

  void handleEncoder(int rot) {
    if (isActive) {
      current = constrain(current + rot, 0, 20);
    }
  }

  bool checkResult(KeychainLED &led) {
    isActive = false;
    showResult = true;
    if (current == target) {
      won = true;
      led.triggerColorShow(3500);
      return true;
    } else {
      won = false;
      led.triggerRedStrobe(2000);
      return false;
    }
  }

  void render(Adafruit_SSD1306 &disp, KeychainLED &led) {
    if (isActive) {
      int elapsed = (millis() - startTime) / 1000;
      int rem = max(0, durationSec - elapsed);

      char badge[8];
      snprintf(badge, sizeof(badge), "%ds", rem);
      drawYellowHeader(disp, "SPIN MATCH", badge);

      disp.setTextSize(1);
      disp.setCursor(26, 24);
      disp.printf("Target : %02d", target);
      disp.setCursor(26, 38);
      disp.printf("You    : %02d", current);
      disp.setCursor(16, 53);
      disp.print("[CLICK TO LOCK]");

      if (rem == 0) {
        isActive = false;
        showResult = true;
        won = false;
        led.triggerRedStrobe(2000);
      }
    } else if (showResult) {
      drawYellowHeader(disp, "SPIN MATCH", won ? "WIN" : "MISS");
      disp.setCursor(20, 28);
      if (won) disp.print("EXACT MATCH!");
      else disp.printf("MISSED! (Was %d)", target);
      disp.setCursor(22, 48);
      disp.print("[CLICK: EXIT]");
    }
  }
};

// ================== APP 3: FOCUS TIMER (POMODORO) ==================
class FocusTimerApp {
public:
  int minutes = 25;
  unsigned long remainingSec = 25 * 60;
  bool running = false;
  unsigned long lastTick = 0;

  void handleEncoder(int rot) {
    if (!running) {
      minutes = constrain(minutes + (rot * 5), 5, 60);
      remainingSec = minutes * 60;
    }
  }

  void toggle() {
    running = !running;
    lastTick = millis();
  }

  // Returns true on the exact frame the timer finishes
  bool update(unsigned long now) {
    if (running && (now - lastTick >= 1000)) {
      lastTick += 1000;
      if (remainingSec > 0) {
        remainingSec--;
      } else {
        running = false;
        remainingSec = minutes * 60;
        return true;
      }
    }
    return false;
  }

  void render(Adafruit_SSD1306 &disp) {
    drawYellowHeader(disp, "FOCUS TIMER", running ? "RUN" : "SET");
    int mins = remainingSec / 60;
    int secs = remainingSec % 60;
    disp.setTextSize(3);
    disp.setCursor(18, 24);
    disp.printf("%02d:%02d", mins, secs);

    disp.setTextSize(1);
    disp.setCursor(14, 53);
    disp.print(running ? "Click:Pause Hold:Back" : "Scroll:Min Click:Go");
  }
};

class DeskLevelApp {
public:
  float offsetX = 0.0f;
  float offsetY = 0.0f;
  float offsetZ = 0.0f;

  void zero(float ax, float ay, float az = 0.0f, bool imuOk = true) {
    if (!imuOk) return;
    offsetX = ax;
    offsetY = ay;
    offsetZ = az;
  }

  void render(Adafruit_SSD1306 &disp, float ax, float ay, float az = 0.0f) {
    drawYellowHeader(disp, "DESK LEVEL", "ZERO");
    int cx = 64, cy = 40;
    disp.drawCircle(cx, cy, 20, SSD1306_WHITE);
    disp.drawCircle(cx, cy, 6, SSD1306_WHITE);

    float horizDelta = (ay - offsetY) + ((az - offsetZ) * 0.65f);
    int bx = constrain(cx + (int)(horizDelta * 3.0f), cx - 16, cx + 16);
    int by = constrain(cy - (int)((ax - offsetX) * 3.0f), cy - 16, cy + 16);
    disp.fillCircle(bx, by, 4, SSD1306_WHITE);
  }
};

// ================== APP 5: ALARM ==================
class AlarmApp {
public:
  int hour = 7;
  int minute = 0;
  bool enabled = false;

  void handleEncoder(int rot) {
    minute = (minute + (rot * 5) + 60) % 60;
  }

  void toggle() {
    enabled = !enabled;
  }

  void render(Adafruit_SSD1306 &disp) {
    drawYellowHeader(disp, "ALARM", enabled ? "ON" : "OFF");
    disp.setTextSize(2);
    disp.setCursor(34, 24);
    disp.printf("%02d:%02d", hour, minute);

    disp.setTextSize(1);
    disp.setCursor(14, 48);
    disp.print(enabled ? "State: ENABLED" : "State: DISABLED");
  }
};

// ================== APP 6: STOPWATCH ==================
class StopwatchApp {
public:
  bool running = false;
  unsigned long startTime = 0;
  unsigned long elapsed = 0;

  void toggle() {
    if (!running) {
      running = true;
      startTime = millis();
    } else {
      running = false;
      elapsed += (millis() - startTime);
    }
  }

  void render(Adafruit_SSD1306 &disp) {
    drawYellowHeader(disp, "STOPWATCH", running ? "RUN" : "STOP");
    unsigned long total = elapsed + (running ? (millis() - startTime) : 0);
    int mins = (total / 60000) % 60;
    int secs = (total / 1000) % 60;
    int cs   = (total % 1000) / 10;

    disp.setTextSize(2);
    disp.setCursor(16, 25);
    disp.printf("%02d:%02d.%02d", mins, secs, cs);

    disp.setTextSize(1);
    disp.setCursor(10, 50);
    disp.print("Click:Start Hold:Back");
  }
};

// ================== APP 7: SAND TIMER (CORNER-SPREADING TOP & BASE-FILLING BOTTOM) ==================
class SandTimerApp {
public:
  int minutes = 5;
  unsigned long totalDurationMs = 5UL * 60UL * 1000UL;
  unsigned long remainingMs = 5UL * 60UL * 1000UL;

  // Exact sand fraction (0.0f = empty, 1.0f = full) in top and bottom bulbs
  float topFill = 1.0f;
  float botFill = 0.0f;

  bool running = false;
  bool flipped = false;
  unsigned long lastTickMs = 0;

  float drainingFrac() const {
    return flipped ? botFill : topFill;
  }

  void syncRemainingTime() {
    float active = drainingFrac();
    remainingMs = (active <= 0.0005f) ? 0UL : (unsigned long)max(1.0f, active * (float)totalDurationMs);
  }

  void handleEncoder(int rot) {
    if (!running) {
      minutes = constrain(minutes + (rot * SAND_ENCODER_STEP), SAND_MIN_MINUTES, SAND_MAX_MINUTES);
      totalDurationMs = (unsigned long)minutes * 60UL * 1000UL;
      remainingMs = totalDurationMs;
      topFill = 1.0f;
      botFill = 0.0f;
      flipped = false;
    }
  }

  void toggle(unsigned long now) {
    if (!running) {
      if (drainingFrac() <= 0.0005f) {
        topFill = 1.0f;
        botFill = 0.0f;
        flipped = false;
        remainingMs = totalDurationMs;
      }
      running = true;
      lastTickMs = now;
    } else {
      running = false;
    }
  }

  // Flip: preserves exact topFill and botFill amounts; switches which bulb drains downward
  void flip(unsigned long now) {
    flipped = !flipped;
    syncRemainingTime();
    running = (drainingFrac() > 0.0005f);
    lastTickMs = now;
  }

  bool update(unsigned long now) {
    if (!running) return false;

    unsigned long dt = now - lastTickMs;
    lastTickMs = now;

    if (totalDurationMs == 0) {
      running = false;
      remainingMs = 0;
      return true;
    }

    float deltaFrac = (float)dt / (float)totalDurationMs;

    if (!flipped) {
      if (topFill <= 0.0005f) {
        topFill = 0.0f;
        remainingMs = 0;
        running = false;
        return true;
      }
      if (deltaFrac >= topFill) {
        botFill = constrain(botFill + topFill, 0.0f, 1.0f);
        topFill = 0.0f;
        remainingMs = 0;
        running = false;
        return true;
      }
      topFill -= deltaFrac;
      botFill = constrain(botFill + deltaFrac, 0.0f, 1.0f);
      syncRemainingTime();
    } else {
      if (botFill <= 0.0005f) {
        botFill = 0.0f;
        remainingMs = 0;
        running = false;
        return true;
      }
      if (deltaFrac >= botFill) {
        topFill = constrain(topFill + botFill, 0.0f, 1.0f);
        botFill = 0.0f;
        remainingMs = 0;
        running = false;
        return true;
      }
      botFill -= deltaFrac;
      topFill = constrain(topFill + deltaFrac, 0.0f, 1.0f);
      syncRemainingTime();
    }

    return false;
  }

  bool grainVisible(int x, int y, uint32_t phase, uint8_t threshold) const {
    uint32_t h = (uint32_t)(x * 374761393UL) ^ (uint32_t)(y * 668265263UL) ^ (phase * 2147483647UL);
    h = (h ^ (h >> 13)) * 1274126177UL;
    return ((h >> 24) & 0x0F) < threshold;
  }

  int upperHalfWidthAt(int y, int topY, int neckY, int maxHalfW) const {
    float u = (float)(y - topY) / (float)(neckY - topY);
    return max(1, (int)round((1.0f - u) * maxHalfW));
  }

  int lowerHalfWidthAt(int y, int neckY, int botY, int maxHalfW) const {
    float u = (float)(y - neckY) / (float)(botY - neckY);
    return max(1, (int)round(u * maxHalfW));
  }

  void render(Adafruit_SSD1306 &disp, unsigned long now) {
    char badge[12];
    unsigned long secLeft = (remainingMs + 999UL) / 1000UL;
    snprintf(badge, sizeof(badge), "%s%02lu:%02lu", flipped ? "REV " : "", secLeft / 60UL, secLeft % 60UL);

    drawYellowHeader(disp, "SAND TIMER", running ? badge : "SET");

    const int cx = 64;
    const int topY = 19;
    const int neckY = 40;
    const int botY = 61;
    const int maxHalfW = 16;

    // Top & bottom caps
    disp.drawFastHLine(cx - maxHalfW - 2, topY, (maxHalfW + 2) * 2 + 1, SSD1306_WHITE);
    disp.drawFastHLine(cx - maxHalfW - 2, botY, (maxHalfW + 2) * 2 + 1, SSD1306_WHITE);

    // Upper & lower glass walls
    for (int y = topY + 1; y < neckY; y++) {
      int w = upperHalfWidthAt(y, topY, neckY, maxHalfW);
      disp.drawPixel(cx - w, y, SSD1306_WHITE);
      disp.drawPixel(cx + w, y, SSD1306_WHITE);
    }
    for (int y = neckY + 1; y < botY; y++) {
      int w = lowerHalfWidthAt(y, neckY, botY, maxHalfW);
      disp.drawPixel(cx - w, y, SSD1306_WHITE);
      disp.drawPixel(cx + w, y, SSD1306_WHITE);
    }

    uint32_t phase = running ? (uint32_t)(now / 150UL) : 0UL;

    // 1. TOP FUNNEL: Spreads outward into side corners above the neck and funnels down at center
    int topSpan = neckY - topY - 2;
    if (topFill > 0.0005f && topSpan > 0) {
      int fillRows = max(1, (int)round(topFill * topSpan));
      for (int y = neckY - 1; y > topY; y--) {
        int distFromNeck = (neckY - 1) - y;
        if (distFromNeck >= fillRows) break;

        int w = upperHalfWidthAt(y, topY, neckY, maxHalfW) - 1;
        if (w <= 0) continue;

        // Allow sand to reach wider corners as fill increases, dipping toward the center throat
        int maxReachX = max(1, (int)round(sqrtf(topFill) * (float)w));
        for (int dx = -maxReachX; dx <= maxReachX; dx++) {
          int centerDip = (w > 1) ? (((w - abs(dx)) * 2) / w) : 0;
          if (distFromNeck < max(1, fillRows - centerDip)) {
            uint8_t thresh = (distFromNeck == fillRows - 1) ? 11 : 15;
            if (grainVisible(cx + dx, y, phase, thresh)) {
              disp.drawPixel(cx + dx, y, SSD1306_WHITE);
            }
          }
        }
      }
    }

    // 2. BOTTOM FUNNEL: Rests along the wide bottom base (botY - 1) and fills upward
    int botSpan = botY - neckY - 2;
    int baseTopY = botY - 1;
    if (botFill > 0.0005f && botSpan > 0) {
      int fillRows = max(1, (int)round(botFill * botSpan));
      baseTopY = constrain((botY - 1) - fillRows, neckY + 1, botY - 1);

      for (int y = botY - 1; y > neckY; y--) {
        int distFromBot = (botY - 1) - y;
        if (distFromBot >= fillRows) break;

        int w = lowerHalfWidthAt(y, neckY, botY, maxHalfW) - 1;
        if (w <= 0) continue;

        for (int dx = -w; dx <= w; dx++) {
          uint8_t thresh = (distFromBot == fillRows - 1) ? 12 : 15;
          if (grainVisible(cx + dx, y, phase, thresh)) {
            disp.drawPixel(cx + dx, y, SSD1306_WHITE);
          }
        }
      }
    }

    // 3. FALLING STREAM: Grains falling straight down from the neck to the bottom base
    if (running && drainingFrac() > 0.0005f) {
      int streamStartY = neckY;
      int streamEndY = (botFill > 0.0005f) ? baseTopY : (botY - 1);
      if (streamEndY > streamStartY) {
        int tick = (int)(now / 45UL);
        for (int y = streamStartY; y < streamEndY; y++) {
          int fallOffset = tick + ((y - streamStartY) / 4);
          if (((y - streamStartY - fallOffset) % 3 + 3) % 3 == 0) {
            disp.drawPixel(cx, y, SSD1306_WHITE);
            if (y > streamStartY + 2 && ((y + fallOffset) % 4 == 0)) {
              int jitterX = (fallOffset & 1) ? 1 : -1;
              disp.drawPixel(cx + jitterX, y, SSD1306_WHITE);
            }
          }
        }
      }
    }

    if (!running) {
      disp.setTextSize(1);
      disp.setTextColor(SSD1306_WHITE);
      disp.setCursor(4, 36);
      disp.printf("%dm", minutes);
    }
  }
};


// ================== APP: FLAPPY BIRD (BONUS STARS & PERSISTENT BEST SCORE) ==================
class FlappyBirdApp {
public:
  struct PipePair {
    int x = 128;
    int gapTopY = 24;
    int gapHeight = 28;
    bool scored = false;
    bool hasStar = false;
    int starOffsetY = 14;
  };

  static const int PIPE_COUNT = 3;
  static const int PIPE_WIDTH = 9;
  static const int PIPE_SPACING = 54;
  static const int PLAY_TOP = BODY_Y;
  static const int PLAY_BOTTOM = SCREEN_H - 2;
  static const int BIRD_X = 28;
  static const int BIRD_W = 8;
  static const int BIRD_H = 7;

  PipePair pipes[PIPE_COUNT];
  float birdY = 35.0f;
  float birdVy = 0.0f;
  float pipeSpeed = 1.25f;
  int score = 0;
  int bestScore = 0;
  bool bestLoaded = false;
  bool started = false;
  bool gameOver = false;
  unsigned long lastStepMs = 0;
  unsigned long flapBoostUntil = 0;
  unsigned long bonusPopUntil = 0;
  int bonusPopX = 0;
  int bonusPopY = 0;
  int spawnCounter = 0;

  void loadBestScore() {
    if (bestLoaded) return;
    bestLoaded = true;
    Preferences prefs;
    if (prefs.begin("deskbuddy", true)) {
      bestScore = prefs.getInt("flappy_best", 0);
      prefs.end();
    }
  }

  void saveBestScoreIfNeeded() {
    if (score > bestScore) {
      bestScore = score;
      Preferences prefs;
      if (prefs.begin("deskbuddy", false)) {
        prefs.putInt("flappy_best", bestScore);
        prefs.end();
      }
    }
  }

  void configurePipe(int idx, int startX, int gapH) {
    pipes[idx].x = startX;
    pipes[idx].gapHeight = gapH;
    pipes[idx].gapTopY = randomGapTop(gapH);
    pipes[idx].scored = false;

    spawnCounter++;
    // Place a bonus star on every 2nd pipe after the first
    pipes[idx].hasStar = (spawnCounter > 1 && (spawnCounter % 2 == 0));
    if (pipes[idx].hasStar) {
      int margin = 6;
      int maxOff = max(margin, gapH - margin);
      pipes[idx].starOffsetY = (int)random(margin, maxOff + 1);
    }
  }

  void reset() {
    loadBestScore();
    birdY = 35.0f;
    birdVy = 0.0f;
    pipeSpeed = 1.25f;
    score = 0;
    started = false;
    gameOver = false;
    lastStepMs = millis();
    flapBoostUntil = 0;
    bonusPopUntil = 0;
    spawnCounter = 0;

    for (int i = 0; i < PIPE_COUNT; i++) {
      configurePipe(i, SCREEN_W + 14 + (i * PIPE_SPACING), 28);
    }
  }

  int randomGapTop(int gapH) const {
    int minTop = PLAY_TOP + 5;
    int maxTop = PLAY_BOTTOM - gapH - 5;
    if (maxTop <= minTop) return minTop;
    return (int)random(minTop, maxTop + 1);
  }

  void flap() {
    unsigned long now = millis();
    if (gameOver) return;
    if (!started) {
      started = true;
      lastStepMs = now;
    }
    birdVy = -2.65f;
    flapBoostUntil = now + 260;
  }

  void stepPhysics(unsigned long now) {
    if (gameOver) return;

    unsigned long dtMs = now - lastStepMs;
    lastStepMs = now;
    if (dtMs > 100) dtMs = 100;
    float dtScale = (float)dtMs / 33.0f;

    if (!started) {
      birdY = 35.0f + sinf((float)now * 0.005f) * 2.5f;
      return;
    }

    const float gravity = 0.21f;
    const float maxFall = 3.2f;

    birdVy = min(maxFall, birdVy + gravity * dtScale);
    birdY += birdVy * dtScale;

    if (birdY < (float)(PLAY_TOP + 1)) {
      birdY = (float)(PLAY_TOP + 1);
      if (birdVy < 0.0f) birdVy = 0.0f;
    }

    if (birdY + (float)BIRD_H >= (float)PLAY_BOTTOM) {
      birdY = (float)(PLAY_BOTTOM - BIRD_H);
      gameOver = true;
      saveBestScoreIfNeeded();
      return;
    }

    pipeSpeed = min(2.15f, 1.25f + ((float)score * 0.02f));

    int bx0 = BIRD_X + 2;
    int by0 = (int)round(birdY) + 2;
    int bx1 = BIRD_X + BIRD_W - 2;
    int by1 = (int)round(birdY) + BIRD_H - 2;
    int birdCenterX = BIRD_X + (BIRD_W / 2);
    int birdCenterY = (int)round(birdY) + (BIRD_H / 2);

    for (int i = 0; i < PIPE_COUNT; i++) {
      pipes[i].x -= (int)max(1, (int)round(pipeSpeed * dtScale));

      int px0 = pipes[i].x;
      int px1 = pipes[i].x + PIPE_WIDTH;
      int gapBottomY = pipes[i].gapTopY + pipes[i].gapHeight;

      // Check star pickup inside the gap
      if (pipes[i].hasStar) {
        int sx = pipes[i].x + (PIPE_WIDTH / 2);
        int sy = pipes[i].gapTopY + pipes[i].starOffsetY;
        if (abs(birdCenterX - sx) <= 6 && abs(birdCenterY - sy) <= 6) {
          pipes[i].hasStar = false;
          score += 2;
          saveBestScoreIfNeeded();
          bonusPopX = sx;
          bonusPopY = max(PLAY_TOP + 2, sy - 6);
          bonusPopUntil = now + 550;
        }
      }

      bool hitX = (bx1 >= px0) && (bx0 <= px1);
      bool hitTopPipe = hitX && (by0 <= pipes[i].gapTopY);
      bool hitBotPipe = hitX && (by1 >= gapBottomY);

      if (hitTopPipe || hitBotPipe) {
        gameOver = true;
        saveBestScoreIfNeeded();
        return;
      }

      if (!pipes[i].scored && (px1 < BIRD_X)) {
        pipes[i].scored = true;
        score++;
        saveBestScoreIfNeeded();
      }
    }

    for (int i = 0; i < PIPE_COUNT; i++) {
      if (pipes[i].x + PIPE_WIDTH < 0) {
        int rightmostX = pipes[i].x;
        for (int j = 0; j < PIPE_COUNT; j++) {
          if (pipes[j].x > rightmostX) rightmostX = pipes[j].x;
        }
        int nextGap = max(24, 28 - (score / 10));
        configurePipe(i, max(SCREEN_W, rightmostX + PIPE_SPACING), nextGap);
      }
    }
  }

  void drawStar(Adafruit_SSD1306 &disp, int cx, int cy, int frameCounter) const {
    if (((frameCounter / 4) % 2) == 0) {
      // 4-point star
      disp.drawFastHLine(cx - 2, cy, 5, SSD1306_WHITE);
      disp.drawFastVLine(cx, cy - 2, 5, SSD1306_WHITE);
      disp.drawPixel(cx - 1, cy - 1, SSD1306_WHITE);
      disp.drawPixel(cx + 1, cy + 1, SSD1306_WHITE);
    } else {
      // Sparkle diamond frame
      disp.drawFastHLine(cx - 3, cy, 7, SSD1306_WHITE);
      disp.drawFastVLine(cx, cy - 3, 7, SSD1306_WHITE);
      disp.drawPixel(cx, cy, SSD1306_BLACK);
    }
  }

  void drawBird(Adafruit_SSD1306 &disp, int x, int y, int frameCounter) const {
    unsigned long now = millis();
    bool fastFlap = (!gameOver && now < flapBoostUntil);
    int wingPeriod = fastFlap ? 2 : 4;
    bool wingUp = gameOver ? false : (((frameCounter / wingPeriod) % 2) == 0);

    // Tail feathers on the left
    disp.drawLine(x - 2, y + 2, x, y + 3, SSD1306_WHITE);
    disp.drawLine(x - 2, y + 5, x, y + 4, SSD1306_WHITE);

    // Main bird body + eye + beak on the right
    disp.fillRoundRect(x, y + 1, BIRD_W, BIRD_H - 1, 2, SSD1306_WHITE);
    disp.drawPixel(x + BIRD_W - 2, y + 2, SSD1306_BLACK);
    disp.fillTriangle(x + BIRD_W, y + 2, x + BIRD_W + 3, y + 3, x + BIRD_W, y + 4, SSD1306_WHITE);

    // Distinct flapping wing
    if (wingUp) {
      disp.drawLine(x + 1, y + 2, x + 3, y - 2, SSD1306_WHITE);
      disp.drawLine(x + 2, y + 2, x + 5, y - 1, SSD1306_WHITE);
      disp.drawPixel(x + 3, y + 2, SSD1306_BLACK);
    } else {
      disp.drawLine(x + 1, y + 4, x + 3, y + 7, SSD1306_WHITE);
      disp.drawLine(x + 2, y + 4, x + 5, y + 6, SSD1306_WHITE);
      disp.drawPixel(x + 3, y + 4, SSD1306_BLACK);
    }
  }

  void render(Adafruit_SSD1306 &disp, int frameCounter) {
    char scoreBadge[10];
    snprintf(scoreBadge, sizeof(scoreBadge), "%d", score);
    drawYellowHeader(disp, "FLAPPY", scoreBadge);

    for (int i = 0; i < PIPE_COUNT; i++) {
      int px = pipes[i].x;
      if (px + PIPE_WIDTH + 2 < 0 || px - 2 >= SCREEN_W) continue;

      int topH = max(0, pipes[i].gapTopY - PLAY_TOP);
      if (topH > 0) {
        disp.fillRect(px, PLAY_TOP, PIPE_WIDTH, topH, SSD1306_WHITE);
        disp.drawRect(px - 1, PLAY_TOP + topH - 3, PIPE_WIDTH + 2, 3, SSD1306_WHITE);
      }

      int botStartY = pipes[i].gapTopY + pipes[i].gapHeight;
      int botH = max(0, PLAY_BOTTOM - botStartY);
      if (botH > 0) {
        disp.fillRect(px, botStartY, PIPE_WIDTH, botH, SSD1306_WHITE);
        disp.drawRect(px - 1, botStartY, PIPE_WIDTH + 2, 3, SSD1306_WHITE);
      }

      if (pipes[i].hasStar) {
        int sx = px + (PIPE_WIDTH / 2);
        int sy = pipes[i].gapTopY + pipes[i].starOffsetY;
        drawStar(disp, sx, sy, frameCounter);
      }
    }

    disp.drawFastHLine(0, PLAY_BOTTOM, SCREEN_W, SSD1306_WHITE);
    int scrollShift = (frameCounter * 2) % 8;
    for (int gx = -scrollShift; gx < SCREEN_W; gx += 8) {
      disp.drawLine(gx, PLAY_BOTTOM + 1, gx - 3, SCREEN_H - 1, SSD1306_WHITE);
    }

    drawBird(disp, BIRD_X, (int)round(birdY), frameCounter);

    unsigned long now = millis();
    if (!gameOver && now < bonusPopUntil) {
      disp.setTextSize(1);
      disp.setTextColor(SSD1306_WHITE);
      disp.setCursor(constrain(bonusPopX - 5, 2, SCREEN_W - 14), bonusPopY);
      disp.print("+2");
    }

    if (!started && !gameOver) {
      disp.setTextSize(1);
      disp.setTextColor(SSD1306_WHITE);
      disp.setCursor(32, 27);
      disp.print("PRESS TO FLAP");
    } else if (gameOver) {
      disp.fillRect(22, 22, 84, 28, SSD1306_BLACK);
      disp.drawRect(22, 22, 84, 28, SSD1306_WHITE);
      disp.setTextSize(1);
      disp.setTextColor(SSD1306_WHITE);
      disp.setCursor(36, 26);
      disp.print("GAME OVER");
      disp.setCursor(28, 38);
      disp.printf("SC:%d BEST:%d", score, bestScore);
    }
  }
};

// ================== APP: MINI DOOM (COMPACT GLYPH SPLASH, WIREFRAME WALLS & MASKED SPRITES) ==================
class MiniDoomApp {
public:
  static const int MAP_W = 10;
  static const int MAP_H = 10;
  static const int RAY_COUNT = 64;
  static const int SLICE_W = 2;
  static const int PLAY_TOP = BODY_Y;
  static const int PLAY_BOTTOM = SCREEN_H - 1;
  static const int PLAY_H = PLAY_BOTTOM - PLAY_TOP + 1;
  static const int ENEMY_COUNT = 7;
  static const int AMMO_COUNT = 3;
  static const int HEALTH_COUNT = 2;
  static const int MAX_HP = 100;
  static const int MAX_AMMO = 60;

  struct Enemy {
    float x = 5.5f;
    float y = 5.5f;
    bool alive = true;
    float speed = 0.028f;
  };

  struct Pickup {
    float x = 2.5f;
    float y = 1.5f;
    int amount = 12;
    bool isHealth = false;
    bool active = true;
  };

  // 0 = open floor, 1 = wall, 2 = door
  uint8_t worldMap[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,2,0,0,0,0,1},
    {1,0,1,1,1,1,2,1,0,1},
    {1,0,1,0,0,0,0,1,0,1},
    {1,0,0,0,1,2,0,0,1,1},
    {1,1,2,1,0,0,1,0,0,1},
    {1,0,0,0,0,1,0,0,0,1},
    {1,0,1,0,0,0,0,1,0,1},
    {1,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1}
  };

  Enemy enemies[ENEMY_COUNT];
  Pickup ammoPickups[AMMO_COUNT];
  Pickup healthPickups[HEALTH_COUNT];

  float posX = 1.5f;
  float posY = 1.5f;
  float dirAngle = 0.0f;
  float baseAx = 0.0f;
  float baseAy = 0.0f;
  bool calibrated = false;
  int hp = MAX_HP;
  int ammo = 42;
  int kills = 0;
  bool gameOver = false;
  bool victory = false;
  bool lastPickupWasHealth = false;

  unsigned long splashUntil = 0;
  unsigned long hintUntil = 0;
  unsigned long startGraceUntil = 0;
  unsigned long shotAnimUntil = 0;
  unsigned long recoilUntil = 0;
  unsigned long hitMarkerUntil = 0;
  unsigned long hurtFlashUntil = 0;
  unsigned long doorMsgUntil = 0;
  unsigned long statusMsgUntil = 0;
  char statusMsg[16] = "";
  unsigned long lastStepMs = 0;
  unsigned long lastEnemyAtkMs = 0;

  bool isSplashActive(unsigned long now) const {
    return (!gameOver && !victory && now < splashUntil);
  }

  void setStatusToast(unsigned long now, const char *msg, unsigned long durMs = 750) {
    snprintf(statusMsg, sizeof(statusMsg), "%s", msg);
    statusMsgUntil = now + durMs;
  }

  void calibrate(float ax, float ay, bool imuOk = true) {
    if (imuOk) {
      baseAx = ax;
      baseAy = ay;
      calibrated = true;
    } else {
      baseAx = 0.0f;
      baseAy = 0.0f;
      calibrated = false;
    }
  }

  void reset(unsigned long now = 0, float ax = 0.0f, float ay = 0.0f, bool imuOk = true) {
    posX = 1.5f;
    posY = 1.5f;
    dirAngle = 0.0f;
    calibrate(ax, ay, imuOk);
    hp = MAX_HP;
    ammo = 42;
    kills = 0;
    gameOver = false;
    victory = false;
    lastPickupWasHealth = false;
    splashUntil = now + 1350;
    hintUntil = now + 5200;
    startGraceUntil = now + 3200;
    shotAnimUntil = 0;
    recoilUntil = 0;
    hitMarkerUntil = 0;
    hurtFlashUntil = 0;
    doorMsgUntil = 0;
    statusMsgUntil = 0;
    statusMsg[0] = '\0';
    lastStepMs = now;
    lastEnemyAtkMs = now;

    worldMap[1][4] = 2;
    worldMap[2][6] = 2;
    worldMap[4][5] = 2;
    worldMap[5][2] = 2;

    const float spawns[ENEMY_COUNT][2] = {
      {5.5f, 1.5f}, {7.5f, 1.5f}, {8.5f, 3.5f}, {4.5f, 3.5f},
      {1.5f, 6.5f}, {4.5f, 6.5f}, {7.5f, 8.5f}
    };
    for (int i = 0; i < ENEMY_COUNT; i++) {
      enemies[i].x = spawns[i][0];
      enemies[i].y = spawns[i][1];
      enemies[i].alive = true;
      enemies[i].speed = 0.026f + ((float)(i % 3) * 0.002f);
    }

    const float ammoCoords[AMMO_COUNT][2] = { {2.5f, 1.5f}, {6.5f, 3.5f}, {3.5f, 7.5f} };
    for (int i = 0; i < AMMO_COUNT; i++) {
      ammoPickups[i].x = ammoCoords[i][0];
      ammoPickups[i].y = ammoCoords[i][1];
      ammoPickups[i].amount = 14;
      ammoPickups[i].isHealth = false;
      ammoPickups[i].active = true;
    }

    const float healthCoords[HEALTH_COUNT][2] = { {8.5f, 1.5f}, {1.5f, 8.5f} };
    for (int i = 0; i < HEALTH_COUNT; i++) {
      healthPickups[i].x = healthCoords[i][0];
      healthPickups[i].y = healthCoords[i][1];
      healthPickups[i].amount = 25;
      healthPickups[i].isHealth = true;
      healthPickups[i].active = true;
    }
  }

  void turn(int rot) {
    if (gameOver || victory) return;
    dirAngle += (float)rot * 0.25f;
  }

  uint8_t cellAt(float x, float y) const {
    int gx = (int)floorf(x);
    int gy = (int)floorf(y);
    if (gx < 0 || gx >= MAP_W || gy < 0 || gy >= MAP_H) return 1;
    return worldMap[gy][gx];
  }

  bool isBlocked(float x, float y) const { return cellAt(x, y) != 0; }

  bool tryOpenDoorInFront() {
    float tx = posX + cosf(dirAngle) * 0.9f;
    float ty = posY + sinf(dirAngle) * 0.9f;
    int gx = (int)floorf(tx);
    int gy = (int)floorf(ty);
    if (gx >= 0 && gx < MAP_W && gy >= 0 && gy < MAP_H && worldMap[gy][gx] == 2) {
      worldMap[gy][gx] = 0;
      return true;
    }
    return false;
  }

  bool hasLineOfSight(float x0, float y0, float x1, float y1) const {
    float dx = x1 - x0, dy = y1 - y0;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = max(1, (int)(dist / 0.1f));
    for (int s = 1; s < steps; s++) {
      float t = (float)s / (float)steps;
      if (isBlocked(x0 + dx * t, y0 + dy * t)) return false;
    }
    return true;
  }

  int findAimedEnemyIndex(float maxRange = 8.5f, float maxAngleDiff = 0.28f) const {
    int bestIdx = -1;
    float bestDist = maxRange;
    for (int i = 0; i < ENEMY_COUNT; i++) {
      if (!enemies[i].alive) continue;
      float dx = enemies[i].x - posX, dy = enemies[i].y - posY;
      float dist = sqrtf(dx * dx + dy * dy);
      if (dist < 0.35f || dist > bestDist) continue;
      float diff = atan2f(dy, dx) - dirAngle;
      while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;
      while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
      if (fabsf(diff) < maxAngleDiff && hasLineOfSight(posX, posY, enemies[i].x, enemies[i].y)) {
        bestDist = dist;
        bestIdx = i;
      }
    }
    return bestIdx;
  }

  int findNearestEnemyTarget(float &outAngle, float &outDist) const {
    int bestIdx = -1;
    float bestDist = 999.0f;
    for (int i = 0; i < ENEMY_COUNT; i++) {
      if (!enemies[i].alive) continue;
      float dx = enemies[i].x - posX, dy = enemies[i].y - posY;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < bestDist) {
        bestDist = d;
        bestIdx = i;
        outAngle = atan2f(dy, dx);
        outDist = d;
      }
    }
    return bestIdx;
  }

  int fire(unsigned long now) {
    if (gameOver || victory) return 0;
    if (isSplashActive(now)) { splashUntil = now; lastStepMs = now; return 0; }
    if (tryOpenDoorInFront()) { doorMsgUntil = now + 700; setStatusToast(now, "DOOR OPEN", 700); return 3; }
    if (ammo <= 0) { setStatusToast(now, "NO AMMO", 650); return 0; }
    ammo--;
    shotAnimUntil = now + 95;
    recoilUntil = now + 210;
    int bestIdx = findAimedEnemyIndex(8.5f, 0.28f);
    if (bestIdx >= 0) {
      enemies[bestIdx].alive = false;
      kills++;
      hitMarkerUntil = now + 160;
      if (kills >= ENEMY_COUNT) victory = true;
      return 2;
    }
    return 1;
  }

  int update(unsigned long now, float ax, float ay, bool imuOk) {
    (void)ay;
    if (gameOver || victory) return 0;
    if (isSplashActive(now)) { lastStepMs = now; lastEnemyAtkMs = now; return 0; }

    int eventCode = 0;
    float moveScale = 1.0f;
    if (now - lastStepMs >= 35) {
      unsigned long dt = now - lastStepMs;
      lastStepMs = now;
      if (dt > 120) dt = 120;
      moveScale = (float)dt / 35.0f;

      if (imuOk) {
        if (!calibrated) calibrate(ax, ay, true);
        float deltaAx = ax - baseAx;
        float deadzone = (fabsf(ax) > 2.5f) ? 1.5f : 0.14f;
        float normScale = (deadzone > 1.0f) ? 5.5f : 0.65f;
        if (fabsf(deltaAx) > deadzone) {
          float moveAmt = constrain(deltaAx / normScale, -1.0f, 1.0f) * 0.095f * moveScale;
          float nx = posX + cosf(dirAngle) * moveAmt;
          float ny = posY + sinf(dirAngle) * moveAmt;
          if (!isBlocked(nx, posY)) posX = nx;
          if (!isBlocked(posX, ny)) posY = ny;
        }
      }
    }

    for (int i = 0; i < AMMO_COUNT; i++) {
      if (!ammoPickups[i].active) continue;
      float dx = ammoPickups[i].x - posX, dy = ammoPickups[i].y - posY;
      if ((dx * dx + dy * dy) <= (0.65f * 0.65f)) {
        ammoPickups[i].active = false;
        ammo = min(MAX_AMMO, ammo + ammoPickups[i].amount);
        lastPickupWasHealth = false;
        setStatusToast(now, "AMMO +14", 750);
        eventCode = 2;
      }
    }
    for (int i = 0; i < HEALTH_COUNT; i++) {
      if (!healthPickups[i].active) continue;
      float dx = healthPickups[i].x - posX, dy = healthPickups[i].y - posY;
      if ((dx * dx + dy * dy) <= (0.65f * 0.65f) && hp < MAX_HP) {
        healthPickups[i].active = false;
        hp = min(MAX_HP, hp + healthPickups[i].amount);
        lastPickupWasHealth = true;
        setStatusToast(now, "MEDKIT +25", 750);
        eventCode = 2;
      }
    }

    if (now < startGraceUntil) return eventCode;

    for (int i = 0; i < ENEMY_COUNT; i++) {
      if (!enemies[i].alive) continue;
      float dx = posX - enemies[i].x, dy = posY - enemies[i].y;
      float dist = sqrtf(dx * dx + dy * dy);
      if (dist > 0.85f && dist < 9.5f) {
        float stepDist = enemies[i].speed * moveScale;
        float ex = enemies[i].x + (dx / dist) * stepDist;
        float ey = enemies[i].y + (dy / dist) * stepDist;
        if (!isBlocked(ex, enemies[i].y)) enemies[i].x = ex;
        if (!isBlocked(enemies[i].x, ey)) enemies[i].y = ey;
      }
      if (dist <= 0.95f && (now - lastEnemyAtkMs >= 1500)) {
        lastEnemyAtkMs = now;
        hp = max(0, hp - 8);
        hurtFlashUntil = now + 180;
        eventCode = 1;
        if (hp <= 0) { gameOver = true; break; }
      }
    }
    return eventCode;
  }

  uint8_t castRay(float rayAngle, bool &hitVertical, float &outDist, float &outU) const {
    float stepSize = 0.035f, dist = 0.0f, maxDist = 10.0f;
    float ca = cosf(rayAngle), sa = sinf(rayAngle);
    while (dist < maxDist) {
      dist += stepSize;
      float rx = posX + ca * dist, ry = posY + sa * dist;
      uint8_t cell = cellAt(rx, ry);
      if (cell != 0) {
        float fx = rx - floorf(rx), fy = ry - floorf(ry);
        hitVertical = (fabsf(fx - 0.5f) > fabsf(fy - 0.5f));
        outU = hitVertical ? fy : fx;
        outDist = dist;
        return cell;
      }
    }
    hitVertical = false; outDist = maxDist; outU = 0.5f;
    return 0;
  }

  void drawFloorPathGuide(Adafruit_SSD1306 &disp, int centerY, float fov, unsigned long now) const {
    for (int i = 0; i < 4; i++) {
      int y = PLAY_BOTTOM - (i * 5);
      if (y <= centerY + 3) break;
      int inset = 14 + (i * 9);
      disp.drawFastHLine(inset, y, 3, SSD1306_WHITE);
      disp.drawFastHLine(SCREEN_W - inset - 3, y, 3, SSD1306_WHITE);
    }

    float targetAngle = 0.0f, targetDist = 0.0f;
    int targetIdx = findNearestEnemyTarget(targetAngle, targetDist);
    if (targetIdx < 0) return;

    float diff = targetAngle - dirAngle;
    while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;
    while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;

    int guideY = PLAY_BOTTOM - 4;
    if (fabsf(diff) < 0.22f) {
      int pulse = ((now / 180) % 2) ? -1 : 0;
      disp.drawLine(64 - 4, guideY + 2 + pulse, 64, guideY - 2 + pulse, SSD1306_WHITE);
      disp.drawLine(64 + 4, guideY + 2 + pulse, 64, guideY - 2 + pulse, SSD1306_WHITE);
    } else if (diff < 0.0f) {
      disp.drawLine(34, guideY, 40, guideY - 3, SSD1306_WHITE);
      disp.drawLine(34, guideY, 40, guideY + 3, SSD1306_WHITE);
      disp.drawFastHLine(34, guideY, 10, SSD1306_WHITE);
    } else {
      disp.drawLine(94, guideY, 88, guideY - 3, SSD1306_WHITE);
      disp.drawLine(94, guideY, 88, guideY + 3, SSD1306_WHITE);
      disp.drawFastHLine(84, guideY, 10, SSD1306_WHITE);
    }
    (void)fov;
  }

  void drawHorizonAndCompass(Adafruit_SSD1306 &disp, int centerY, float fov) const {
    if (centerY < PLAY_TOP || centerY > PLAY_BOTTOM) return;

    for (int hx = 0; hx < SCREEN_W; hx += 6) {
      if (hx < 24 && centerY < PLAY_TOP + 23) continue;
      disp.drawFastHLine(hx, centerY, 2, SSD1306_WHITE);
    }

    const int tickX = SCREEN_W / 2;
    disp.drawFastVLine(tickX, max(PLAY_TOP, centerY - 2), min(PLAY_BOTTOM, centerY + 2) - max(PLAY_TOP, centerY - 2) + 1, SSD1306_WHITE);

    const float stepRad = (float)M_PI / 6.0f;
    float baseTick = floorf(dirAngle / stepRad) * stepRad;
    for (int k = -3; k <= 3; k++) {
      float ang = baseTick + (float)k * stepRad;
      float diff = ang - dirAngle;
      while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;
      while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
      if (fabsf(diff) > fov * 0.5f) continue;
      int sx = (int)roundf(((diff / (fov * 0.5f)) * 0.5f + 0.5f) * (float)(SCREEN_W - 1));
      if (sx < 24 && centerY < PLAY_TOP + 23) continue;
      if (sx == tickX) continue;
      disp.drawFastVLine(sx, max(PLAY_TOP, centerY - 1), min(PLAY_BOTTOM, centerY + 1) - max(PLAY_TOP, centerY - 1) + 1, SSD1306_WHITE);
    }
  }

  void drawBorderWalls(Adafruit_SSD1306 &disp,
                       const uint8_t *wallCell,
                       const int *wallTop,
                       const int *wallBot,
                       const float *wallU,
                       const float *depthBuf) const {
    for (int r = 0; r < RAY_COUNT; r++) {
      uint8_t c = wallCell[r];
      if (c == 0) continue;

      int x0 = r * SLICE_W;
      int x1 = min(SCREEN_W - 1, x0 + SLICE_W - 1);
      int y0 = wallTop[r];
      int y1 = wallBot[r];
      int h = max(1, y1 - y0 + 1);

      if (c == 2) {
        disp.drawFastHLine(x0, y0, SLICE_W, SSD1306_WHITE);
        disp.drawFastHLine(x0, y1, SLICE_W, SSD1306_WHITE);
        if (h >= 10) {
          disp.drawFastHLine(x0, y0 + 2, SLICE_W, SSD1306_WHITE);
          disp.drawFastHLine(x0, y1 - 2, SLICE_W, SSD1306_WHITE);
        }
        bool edgeL = (r == 0 || wallCell[r - 1] != 2 || wallTop[r - 1] != y0);
        bool edgeR = (r == RAY_COUNT - 1 || wallCell[r + 1] != 2 || wallTop[r + 1] != y0);
        if (edgeL) disp.drawFastVLine(x0, y0, h, SSD1306_WHITE);
        if (edgeR) disp.drawFastVLine(x1, y0, h, SSD1306_WHITE);

        if (wallU[r] > 0.45f && wallU[r] < 0.55f) {
          disp.drawFastVLine(x0 + (SLICE_W / 2), y0, h, SSD1306_WHITE);
          int latchY = y0 + (h / 2);
          disp.drawPixel(x0, latchY, SSD1306_WHITE);
          disp.drawPixel(x1, latchY, SSD1306_WHITE);
        }
      } else {
        disp.drawFastHLine(x0, y0, SLICE_W, SSD1306_WHITE);
        disp.drawFastHLine(x0, y1, SLICE_W, SSD1306_WHITE);

        if (h >= 14 && (r % 3 == 0) && depthBuf[r] < 6.0f) {
          int railY = y0 + (h / 2);
          disp.drawFastHLine(x0, railY, SLICE_W, SSD1306_WHITE);
        }

        if (r == 0 || wallCell[r - 1] == 0 || wallTop[r - 1] > y0 || wallBot[r - 1] < y1) {
          int prevTop = (r == 0 || wallCell[r - 1] == 0) ? y1 : min(y1, max(y0, wallTop[r - 1]));
          int prevBot = (r == 0 || wallCell[r - 1] == 0) ? y0 : max(y0, min(y1, wallBot[r - 1]));
          disp.drawFastVLine(x0, y0, max(1, prevTop - y0 + 1), SSD1306_WHITE);
          disp.drawFastVLine(x0, prevBot, max(1, y1 - prevBot + 1), SSD1306_WHITE);
        }

        if (r == RAY_COUNT - 1 || wallCell[r + 1] == 0 || wallTop[r + 1] > y0 || wallBot[r + 1] < y1) {
          int nextTop = (r == RAY_COUNT - 1 || wallCell[r + 1] == 0) ? y1 : min(y1, max(y0, wallTop[r + 1]));
          int nextBot = (r == RAY_COUNT - 1 || wallCell[r + 1] == 0) ? y0 : max(y0, min(y1, wallBot[r + 1]));
          disp.drawFastVLine(x1, y0, max(1, nextTop - y0 + 1), SSD1306_WHITE);
          disp.drawFastVLine(x1, nextBot, max(1, y1 - nextBot + 1), SSD1306_WHITE);
        }
      }
    }
  }

  void drawPickupSprite(Adafruit_SSD1306 &disp, int cx, int bottomY, int w, int h, const float *depthBuf, float dist, bool isHealth) const {
    int topY = max(PLAY_TOP + 1, bottomY - h);
    int botY = min(PLAY_BOTTOM, bottomY);
    if (botY < topY || w < 3) return;
    int leftX = cx - (w / 2), rightX = cx + (w / 2);

    for (int sx = max(0, leftX - 1); sx <= min(SCREEN_W - 1, rightX + 1); sx++) {
      int rayIdx = constrain(sx / SLICE_W, 0, RAY_COUNT - 1);
      if (dist >= depthBuf[rayIdx] + 0.12f) continue;
      disp.drawFastVLine(sx, max(PLAY_TOP, topY - 1), min(PLAY_BOTTOM, botY + 1) - max(PLAY_TOP, topY - 1) + 1, SSD1306_BLACK);
    }
    for (int sx = max(0, leftX); sx <= min(SCREEN_W - 1, rightX); sx++) {
      int rayIdx = constrain(sx / SLICE_W, 0, RAY_COUNT - 1);
      if (dist >= depthBuf[rayIdx] + 0.12f) continue;
      disp.drawFastVLine(sx, topY, botY - topY + 1, SSD1306_WHITE);
      if (w >= 6 && h >= 5 && sx > leftX && sx < rightX && (botY - topY) >= 3) {
        if (isHealth) {
          if (sx == cx || (topY + ((botY - topY) / 2)) == (topY + 2)) disp.drawPixel(sx, topY + ((botY - topY) / 2), SSD1306_BLACK);
        } else {
          disp.drawPixel(sx, topY + 1, SSD1306_BLACK);
        }
      }
    }
  }

  void drawHumanEnemySprite(Adafruit_SSD1306 &disp, int cx, int bottomY, int w, int h, const float *depthBuf, float dist, unsigned long now) const {
#if defined(BMP_IMP_WIDTH) && defined(BMP_IMP_HEIGHT) && defined(BMP_IMP_COUNT)
    int strideBob = (int)(sinf((float)now * 0.014f + dist) * 1.5f);
    int topY = max(PLAY_TOP + 1, bottomY - h + strideBob);
    int botY = min(PLAY_BOTTOM - 1, bottomY + strideBob);
    int actualH = botY - topY + 1;
    if (actualH < 6 || w < 5) return;

    int frameIdx = (int)((now / 220 + (unsigned long)(dist * 3.0f)) % BMP_IMP_COUNT);
    int rowBytes = (BMP_IMP_WIDTH + 7) / 8;
    int frameBytes = rowBytes * BMP_IMP_HEIGHT;
    const uint8_t *bits = bmp_imp_bits + frameIdx * frameBytes;
    const uint8_t *mask = bmp_imp_mask + frameIdx * frameBytes;
    int leftX = cx - (w / 2);

    for (int dy = 0; dy < actualH; dy++) {
      int py = topY + dy;
      int sy = (dy * BMP_IMP_HEIGHT) / actualH;
      for (int dx = 0; dx < w; dx++) {
        int px = leftX + dx;
        if (px < 0 || px >= SCREEN_W) continue;
        int rayIdx = constrain(px / SLICE_W, 0, RAY_COUNT - 1);
        if (dist >= depthBuf[rayIdx] + 0.12f) continue;

        int sx = (dx * BMP_IMP_WIDTH) / w;
        uint8_t bit = (uint8_t)(0x80 >> (sx & 7));
        int off = sy * rowBytes + (sx >> 3);
        if (pgm_read_byte(mask + off) & bit) {
          uint16_t col = (pgm_read_byte(bits + off) & bit) ? SSD1306_WHITE : SSD1306_BLACK;
          disp.drawPixel(px, py, col);
        }
      }
    }
#else
    (void)disp; (void)cx; (void)bottomY; (void)w; (void)h; (void)depthBuf; (void)dist; (void)now;
#endif
  }

  void drawAimLock(Adafruit_SSD1306 &disp, int cx, int cy, int w, int h) const {
    int halfW = max(5, (w / 2) + 2), halfH = max(6, (h / 2) + 2);
    int left = max(1, cx - halfW), right = min(SCREEN_W - 2, cx + halfW);
    int top = max(PLAY_TOP + 1, cy - halfH), bot = min(PLAY_BOTTOM - 1, cy + halfH);
    int tick = 3;
    disp.drawFastHLine(left, top, tick, SSD1306_WHITE); disp.drawFastVLine(left, top, tick, SSD1306_WHITE);
    disp.drawFastHLine(right - tick + 1, top, tick, SSD1306_WHITE); disp.drawFastVLine(right, top, tick, SSD1306_WHITE);
    disp.drawFastHLine(left, bot, tick, SSD1306_WHITE); disp.drawFastVLine(left, bot - tick + 1, tick, SSD1306_WHITE);
    disp.drawFastHLine(right - tick + 1, bot, tick, SSD1306_WHITE); disp.drawFastVLine(right, bot - tick + 1, tick, SSD1306_WHITE);
  }

  void drawGunViewmodel(Adafruit_SSD1306 &disp, unsigned long now, int centerY) const {
    (void)centerY;
    const int drawW = 24;
    const int drawH = 22;
    int recoilY = (now < recoilUntil) ? 3 : 0;
    int pumpX = 0;
    if (now >= shotAnimUntil && now < recoilUntil) {
      pumpX = (((now / 55) % 2) == 0) ? -2 : 2;
    }

    int gunX = 52 + pumpX;
    int gunY = (PLAY_BOTTOM - drawH + 2) + recoilY;

    if (now < shotAnimUntil) {
      const int fireW = 18;
      const int fireH = 14;
      int fireX = gunX + 3;
      int fireY = max(PLAY_TOP, gunY - fireH + 4);
      int fRowBytes = (BMP_FIRE_WIDTH + 7) / 8;
      for (int dy = 0; dy < fireH; dy++) {
        int py = fireY + dy;
        if (py < PLAY_TOP || py > PLAY_BOTTOM) continue;
        int sy = (dy * BMP_FIRE_HEIGHT) / fireH;
        for (int dx = 0; dx < fireW; dx++) {
          int px = fireX + dx;
          if (px < 0 || px >= SCREEN_W) continue;
          int sx = (dx * BMP_FIRE_WIDTH) / fireW;
          uint8_t bit = (uint8_t)(0x80 >> (sx & 7));
          if (pgm_read_byte(bmp_fire_bits + sy * fRowBytes + (sx >> 3)) & bit) {
            disp.drawPixel(px, py, SSD1306_WHITE);
          }
        }
      }
    }

    int rowBytes = (BMP_GUN_WIDTH + 7) / 8;
    for (int dy = 0; dy < drawH; dy++) {
      int py = gunY + dy;
      if (py < PLAY_TOP || py > PLAY_BOTTOM) continue;
      int sy = (dy * BMP_GUN_HEIGHT) / drawH;
      for (int dx = 0; dx < drawW; dx++) {
        int px = gunX + dx;
        if (px < 0 || px >= SCREEN_W) continue;
        int sx = (dx * BMP_GUN_WIDTH) / drawW;
        uint8_t bit = (uint8_t)(0x80 >> (sx & 7));
        int off = sy * rowBytes + (sx >> 3);
        if (pgm_read_byte(bmp_gun_mask + off) & bit) {
          uint16_t col = (pgm_read_byte(bmp_gun_bits + off) & bit) ? SSD1306_WHITE : SSD1306_BLACK;
          disp.drawPixel(px, py, col);
        }
      }
    }
  }

  void drawRadarMinimap(Adafruit_SSD1306 &disp, unsigned long now) const {
    const int rx = 2, ry = PLAY_TOP + 2, scale = 2;
    const int rw = MAP_W * scale, rh = MAP_H * scale;
    disp.fillRect(rx - 1, ry - 1, rw + 2, rh + 2, SSD1306_BLACK);
    disp.drawRect(rx - 1, ry - 1, rw + 2, rh + 2, SSD1306_WHITE);
    for (int gy = 0; gy < MAP_H; gy++) {
      for (int gx = 0; gx < MAP_W; gx++) {
        uint8_t c = worldMap[gy][gx];
        int px = rx + gx * scale, py = ry + gy * scale;
        if (c == 1) disp.drawPixel(px, py, SSD1306_WHITE);
        else if (c == 2 && (((now / 250) % 2) == 0)) {
          disp.drawPixel(px, py, SSD1306_WHITE);
          disp.drawPixel(px + 1, py, SSD1306_WHITE);
        }
      }
    }
    for (int i = 0; i < AMMO_COUNT; i++) {
      if (!ammoPickups[i].active) continue;
      disp.drawPixel(rx + constrain((int)(ammoPickups[i].x * scale), 1, rw - 2),
                     ry + constrain((int)(ammoPickups[i].y * scale), 1, rh - 2), SSD1306_WHITE);
    }
    for (int i = 0; i < HEALTH_COUNT; i++) {
      if (!healthPickups[i].active) continue;
      int hx = rx + constrain((int)(healthPickups[i].x * scale), 1, rw - 2);
      int hy = ry + constrain((int)(healthPickups[i].y * scale), 1, rh - 2);
      disp.drawPixel(hx, hy, SSD1306_WHITE); disp.drawPixel(hx + 1, hy, SSD1306_WHITE);
    }
    bool blinkEnemy = (((now / 180) % 2) == 0);
    for (int i = 0; i < ENEMY_COUNT; i++) {
      if (!enemies[i].alive) continue;
      int ex = rx + constrain((int)(enemies[i].x * scale), 1, rw - 2);
      int ey = ry + constrain((int)(enemies[i].y * scale), 1, rh - 2);
      if (blinkEnemy) disp.fillRect(ex - 1, ey - 1, 2, 2, SSD1306_WHITE);
    }
    int ppx = rx + constrain((int)(posX * scale), 1, rw - 2);
    int ppy = ry + constrain((int)(posY * scale), 1, rh - 2);
    int tipX = ppx + (int)roundf(cosf(dirAngle) * 4.0f);
    int tipY = ppy + (int)roundf(sinf(dirAngle) * 4.0f);
    disp.drawPixel(ppx, ppy, SSD1306_WHITE);
    disp.drawLine(ppx, ppy, tipX, tipY, SSD1306_WHITE);
  }

  void drawSplashScreen(Adafruit_SSD1306 &disp, unsigned long now) const {
    drawYellowHeader(disp, "DOOM", "v1");
    const int boxX = 14, boxY = PLAY_TOP + 9, boxW = SCREEN_W - 28, boxH = PLAY_H - 18;
    disp.drawRect(boxX, boxY, boxW, boxH, SSD1306_WHITE);
    if (((now / 260) % 2) == 0) disp.drawRect(boxX + 2, boxY + 2, boxW - 4, boxH - 4, SSD1306_WHITE);

    static const uint8_t glyphD[7] = { 0b11110, 0b10011, 0b10001, 0b10001, 0b10001, 0b10011, 0b11110 };
    static const uint8_t glyphO[7] = { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 };
    static const uint8_t glyphM[7] = { 0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001 };
    const uint8_t *letters[4] = { glyphD, glyphO, glyphO, glyphM };
    const int scale = 3, glyphW = 5 * scale, gap = 4;
    const int startX = (SCREEN_W - (4 * glyphW + 3 * gap)) / 2;
    const int startY = boxY + ((boxH - (7 * scale)) / 2);

    for (int l = 0; l < 4; l++) {
      int gx0 = startX + l * (glyphW + gap);
      for (int row = 0; row < 7; row++) {
        uint8_t bits = letters[l][row];
        for (int col = 0; col < 5; col++) {
          if (bits & (1 << (4 - col))) {
            int px = gx0 + col * scale, py = startY + row * scale;
            disp.fillRect(px, py, scale, scale, SSD1306_WHITE);
            if (row == 0 || row == 6) disp.drawPixel(px + 1, py + 1, SSD1306_BLACK);
          }
        }
      }
    }
  }

  void render(Adafruit_SSD1306 &disp, unsigned long now) {
    if (isSplashActive(now)) { drawSplashScreen(disp, now); return; }

    char badge[14];
    if (victory) snprintf(badge, sizeof(badge), "CLEAR");
    else if (gameOver) snprintf(badge, sizeof(badge), "DEAD");
    else snprintf(badge, sizeof(badge), "H%d A%d", hp, ammo);
    drawYellowHeader(disp, "DOOM", badge);

    float depthBuf[RAY_COUNT];
    uint8_t wallCell[RAY_COUNT];
    int wallTop[RAY_COUNT];
    int wallBot[RAY_COUNT];
    float wallU[RAY_COUNT];

    const float fov = 1.05f;
    int centerY = PLAY_TOP + (PLAY_H / 2);

    drawHorizonAndCompass(disp, centerY, fov);
    drawFloorPathGuide(disp, centerY, fov, now);

    for (int r = 0; r < RAY_COUNT; r++) {
      float camX = ((float)r / (float)(RAY_COUNT - 1)) * 2.0f - 1.0f;
      float rayAngle = dirAngle + camX * (fov * 0.5f);
      bool verticalHit = false;
      float rawDist = 10.0f, hitU = 0.5f;
      uint8_t cell = castRay(rayAngle, verticalHit, rawDist, hitU);
      float perpDist = max(0.25f, rawDist * cosf(rayAngle - dirAngle));
      depthBuf[r] = perpDist;
      wallCell[r] = cell;
      wallU[r] = hitU;

      if (cell != 0) {
        int wallH = constrain((int)((float)PLAY_H / perpDist), 2, PLAY_H);
        wallTop[r] = max(PLAY_TOP, centerY - (wallH / 2));
        wallBot[r] = min(PLAY_BOTTOM, centerY + (wallH / 2));
      } else {
        wallTop[r] = centerY;
        wallBot[r] = centerY;
      }
    }

    drawBorderWalls(disp, wallCell, wallTop, wallBot, wallU, depthBuf);

    for (int i = 0; i < AMMO_COUNT; i++) {
      if (!ammoPickups[i].active) continue;
      float dx = ammoPickups[i].x - posX, dy = ammoPickups[i].y - posY;
      float dist = sqrtf(dx * dx + dy * dy);
      if (dist < 0.35f || dist > 8.5f) continue;
      float relAngle = atan2f(dy, dx) - dirAngle;
      while (relAngle > (float)M_PI) relAngle -= 2.0f * (float)M_PI;
      while (relAngle < -(float)M_PI) relAngle += 2.0f * (float)M_PI;
      if (fabsf(relAngle) > fov * 0.65f) continue;
      int screenX = (int)round(((relAngle / (fov * 0.5f)) * 0.5f + 0.5f) * (float)SCREEN_W);
      int pH = constrain((int)((float)(PLAY_H * 0.22f) / dist), 3, 12);
      int pW = max(4, (pH * 5) / 4);
      int groundY = min(PLAY_BOTTOM, centerY + (int)((float)(PLAY_H * 0.425f) / dist));
      drawPickupSprite(disp, screenX, groundY, pW, pH, depthBuf, dist, false);
    }

    for (int i = 0; i < HEALTH_COUNT; i++) {
      if (!healthPickups[i].active) continue;
      float dx = healthPickups[i].x - posX, dy = healthPickups[i].y - posY;
      float dist = sqrtf(dx * dx + dy * dy);
      if (dist < 0.35f || dist > 8.5f) continue;
      float relAngle = atan2f(dy, dx) - dirAngle;
      while (relAngle > (float)M_PI) relAngle -= 2.0f * (float)M_PI;
      while (relAngle < -(float)M_PI) relAngle += 2.0f * (float)M_PI;
      if (fabsf(relAngle) > fov * 0.65f) continue;
      int screenX = (int)round(((relAngle / (fov * 0.5f)) * 0.5f + 0.5f) * (float)SCREEN_W);
      int pH = constrain((int)((float)(PLAY_H * 0.24f) / dist), 4, 13);
      int pW = max(5, (pH * 5) / 4);
      int groundY = min(PLAY_BOTTOM, centerY + (int)((float)(PLAY_H * 0.425f) / dist));
      drawPickupSprite(disp, screenX, groundY, pW, pH, depthBuf, dist, true);
    }

    int aimedIdx = findAimedEnemyIndex(8.5f, 0.28f);
    int order[ENEMY_COUNT];
    float dists[ENEMY_COUNT];
    for (int i = 0; i < ENEMY_COUNT; i++) {
      order[i] = i;
      float dx = enemies[i].x - posX, dy = enemies[i].y - posY;
      dists[i] = sqrtf(dx * dx + dy * dy);
    }
    for (int i = 0; i < ENEMY_COUNT; i++) {
      for (int j = i + 1; j < ENEMY_COUNT; j++) {
        if (dists[order[j]] > dists[order[i]]) { int tmp = order[i]; order[i] = order[j]; order[j] = tmp; }
      }
    }

    for (int idx = 0; idx < ENEMY_COUNT; idx++) {
      int i = order[idx];
      if (!enemies[i].alive) continue;
      float dist = dists[i];
      if (dist < 0.45f || dist > 9.0f) continue;
      float dx = enemies[i].x - posX, dy = enemies[i].y - posY;
      float relAngle = atan2f(dy, dx) - dirAngle;
      while (relAngle > (float)M_PI) relAngle -= 2.0f * (float)M_PI;
      while (relAngle < -(float)M_PI) relAngle += 2.0f * (float)M_PI;
      if (fabsf(relAngle) > fov * 0.65f) continue;
      int screenX = (int)round(((relAngle / (fov * 0.5f)) * 0.5f + 0.5f) * (float)SCREEN_W);
      int maxAllowedH = min(PLAY_H - 6, 36);
      int spriteH = constrain((int)((float)(PLAY_H * 0.72f) / dist), 8, maxAllowedH);
      int spriteW = constrain((spriteH * 3) / 5, 5, 22);
      int groundY = min(PLAY_BOTTOM - 1, centerY + (spriteH / 2) + 2);
      drawHumanEnemySprite(disp, screenX, groundY, spriteW, spriteH, depthBuf, dist, now);
      if (i == aimedIdx) drawAimLock(disp, screenX, max(PLAY_TOP + 2, groundY - (spriteH / 2)), spriteW, spriteH);
    }

    int gap = (aimedIdx >= 0) ? 4 : 3;
    disp.drawFastHLine(64 - gap - 2, centerY, 2, SSD1306_WHITE);
    disp.drawFastHLine(64 + gap + 1, centerY, 2, SSD1306_WHITE);
    disp.drawFastVLine(64, centerY - gap - 2, 2, SSD1306_WHITE);
    disp.drawFastVLine(64, centerY + gap + 1, 2, SSD1306_WHITE);
    if (aimedIdx >= 0) disp.drawPixel(64, centerY, SSD1306_WHITE);

    if (now < hitMarkerUntil) {
      disp.drawLine(61, centerY - 3, 63, centerY - 1, SSD1306_WHITE);
      disp.drawLine(67, centerY - 3, 65, centerY - 1, SSD1306_WHITE);
      disp.drawLine(61, centerY + 3, 63, centerY + 1, SSD1306_WHITE);
      disp.drawLine(67, centerY + 3, 65, centerY + 1, SSD1306_WHITE);
    }

    drawGunViewmodel(disp, now, centerY);
    drawRadarMinimap(disp, now);

    if (now < hurtFlashUntil) disp.drawRect(0, PLAY_TOP, SCREEN_W, PLAY_H, SSD1306_WHITE);

    if (!gameOver && !victory && now < doorMsgUntil) {
      disp.fillRect(38, PLAY_TOP + 4, 52, 11, SSD1306_BLACK);
      disp.drawRect(38, PLAY_TOP + 4, 52, 11, SSD1306_WHITE);
      disp.setTextSize(1); disp.setTextColor(SSD1306_WHITE); disp.setCursor(44, PLAY_TOP + 6);
      disp.print("DOOR OPEN");
    } else if (!gameOver && !victory && now < statusMsgUntil && statusMsg[0] != '\0') {
      disp.fillRect(34, PLAY_TOP + 4, 62, 11, SSD1306_BLACK);
      disp.drawRect(34, PLAY_TOP + 4, 62, 11, SSD1306_WHITE);
      disp.setTextSize(1); disp.setTextColor(SSD1306_WHITE); disp.setCursor(38, PLAY_TOP + 6);
      disp.print(statusMsg);
    } else if (!gameOver && !victory && now < hintUntil) {
      disp.fillRect(30, PLAY_TOP + 2, 94, 10, SSD1306_BLACK);
      disp.setTextSize(1); disp.setTextColor(SSD1306_WHITE); disp.setCursor(32, PLAY_TOP + 3);
      disp.print("ROT:TURN BTN:FIRE");
    }

    if (gameOver || victory) {
      disp.fillRect(18, 22, 92, 30, SSD1306_BLACK);
      disp.drawRect(18, 22, 92, 30, SSD1306_WHITE);
      disp.setTextSize(1); disp.setTextColor(SSD1306_WHITE); disp.setCursor(36, 25);
      disp.print(victory ? "STAGE CLEAR" : "YOU DIED");
      disp.setCursor(24, 38);
      disp.printf("K:%d/%d BTN:RETRY", kills, ENEMY_COUNT);
    }
  }
};


// ================== APP: SUPER MARIO (AZ TILT, LONGER STAGE, ROLLING DUCK, TINKRWAVE OUTRO) ==================
class SuperMarioApp {
public:
  static const int PLAY_TOP = BODY_Y;
  static const int GROUND_Y = SCREEN_H - 7;

  static const int SMALL_W = 7;
  static const int SMALL_H = 10;
  static const int BIG_W = 8;
  static const int BIG_H = 13;

  static const int BRICK_COUNT = 8;
  static const int PIPE_COUNT = 6;
  static const int ENEMY_COUNT = 6;
  static const int DUCK_COUNT = 3;
  static const int FIREBALL_COUNT = 3;
  static const int DEBRIS_COUNT = 8;

  struct Brick {
    float x = 60.0f;
    int y = 38;
    int w = 14;
    int h = 6;
    bool active = true;
    bool isQuestion = false;
    bool used = false;
    bool hasCoin = false;
    bool coinCollected = false;
    float bumpOffset = 0.0f;
  };

  struct BrickDebris {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
  };

  struct Pipe {
    float x = 110.0f;
    int w = 12;
    int h = 11;
  };

  struct Walker {
    float x = 120.0f;
    float y = (float)(GROUND_Y - 6);
    float vx = -0.65f;
    bool alive = true;
  };

  struct Duck {
    float x = 140.0f;
    float y = (float)(GROUND_Y - 7);
    float vx = -0.60f;
    float rollVx = 0.0f;
    bool alive = true;
    bool rolling = false;
  };

  struct Fireball {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 3.2f;
    float vy = -1.0f;
  };

  struct Mushroom {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float vx = -1.15f;
    float vy = 0.0f;
  };

  Brick bricks[BRICK_COUNT];
  BrickDebris debris[DEBRIS_COUNT];
  Pipe pipes[PIPE_COUNT];
  Walker enemies[ENEMY_COUNT];
  Duck ducks[DUCK_COUNT];
  Fireball fireballs[FIREBALL_COUNT];
  Mushroom mushroom;

  float posX = 24.0f;
  float posY = (float)(GROUND_Y - SMALL_H);
  float velY = 0.0f;
  bool onGround = true;
  bool facingRight = true;
  bool isBig = false;
  int lives = 2;
  int score = 0;
  int bestScore = 0;
  bool bestLoaded = false;
  bool gameOver = false;
  bool stageCleared = false;

  float baseAx = 0.0f;
  float baseAy = 0.0f;
  float baseAz = 0.0f;
  bool calibrated = false;
  float tiltSign = 1.0f; // Confirmed: right tilt increases Z (+), left tilt decreases Z (-)

  float pitGapX = 165.0f;
  int pitGapW = 14;
  float flagpoleX = 760.0f; // Longer stage run
  int nextSpawnCounter = 0;

  unsigned long lastStepMs = 0;
  unsigned long invulnUntil = 0;
  uint8_t pendingSound = 0; // 0=none, 1=jump, 2=coin, 3=stomp, 4=die, 5=fireball, 6=powerup

  int playerW() const { return isBig ? BIG_W : SMALL_W; }
  int playerH() const { return isBig ? BIG_H : SMALL_H; }

  void loadBest() {
    if (bestLoaded) return;
    bestLoaded = true;
    Preferences prefs;
    if (prefs.begin("deskbuddy", true)) {
      bestScore = prefs.getInt("mario_best", 0);
      prefs.end();
    }
  }

  void saveBestIfNeeded() {
    if (score > bestScore) {
      bestScore = score;
      Preferences prefs;
      if (prefs.begin("deskbuddy", false)) {
        prefs.putInt("mario_best", bestScore);
        prefs.end();
      }
    }
  }

  void calibrate(float ax, float ay, float az, bool imuOk = true) {
    if (imuOk) {
      baseAx = ax;
      baseAy = ay;
      baseAz = az;
      calibrated = true;
    } else {
      baseAx = 0.0f;
      baseAy = 0.0f;
      baseAz = 0.0f;
      calibrated = false;
    }
  }

  void setupBrick(int idx, float x, int y, bool question, bool coin) {
    bricks[idx].x = x;
    bricks[idx].y = y;
    bricks[idx].w = 14;
    bricks[idx].h = 6;
    bricks[idx].active = true;
    bricks[idx].isQuestion = question;
    bricks[idx].used = false;
    bricks[idx].hasCoin = coin;
    bricks[idx].coinCollected = false;
    bricks[idx].bumpOffset = 0.0f;
  }

  void spawnDebris(float cx, float cy) {
    int spawned = 0;
    for (int i = 0; i < DEBRIS_COUNT && spawned < 4; i++) {
      if (!debris[i].active) {
        debris[i].active = true;
        debris[i].x = cx + ((spawned % 2 == 0) ? -2.0f : 2.0f);
        debris[i].y = cy + ((spawned < 2) ? -1.0f : 1.0f);
        debris[i].vx = ((spawned % 2 == 0) ? -1.4f : 1.4f) + ((float)(spawned) * 0.25f);
        debris[i].vy = -2.4f - (float)(spawned % 2) * 0.8f;
        spawned++;
      }
    }
  }

  void setupPipe(int idx, float x, int h) {
    pipes[idx].x = x;
    pipes[idx].w = 12;
    pipes[idx].h = h;
  }

  void spawnEnemy(int idx, float x) {
    enemies[idx].x = x;
    enemies[idx].y = (float)(GROUND_Y - 6);
    enemies[idx].vx = -(0.65f + (float)(score / 15) * 0.08f);
    enemies[idx].alive = true;
  }

  void spawnDuck(int idx, float x) {
    ducks[idx].x = x;
    ducks[idx].y = (float)(GROUND_Y - 7);
    ducks[idx].vx = -0.60f;
    ducks[idx].rollVx = 0.0f;
    ducks[idx].alive = true;
    ducks[idx].rolling = false;
  }

  void reset(unsigned long now = 0, float ax = 0.0f, float ay = 0.0f, float az = 0.0f, bool imuOk = true) {
    loadBest();
    isBig = false;
    lives = 2;
    posX = 24.0f;
    posY = (float)(GROUND_Y - SMALL_H);
    velY = 0.0f;
    onGround = true;
    facingRight = true;
    gameOver = false;
    stageCleared = false;
    score = 0;

    calibrated = false;
    calibrate(ax, ay, az, imuOk);

    pitGapX = 165.0f;
    pitGapW = 14;
    flagpoleX = 760.0f; // Longer stage run
    nextSpawnCounter = 0;
    lastStepMs = now;
    invulnUntil = now + 800;
    pendingSound = 0;
    mushroom.active = false;

    for (int i = 0; i < FIREBALL_COUNT; i++) {
      fireballs[i].active = false;
    }
    for (int i = 0; i < DEBRIS_COUNT; i++) {
      debris[i].active = false;
    }

    setupBrick(0, 56.0f, GROUND_Y - 22, false, false);
    setupBrick(1, 74.0f, GROUND_Y - 22, true, false);
    setupBrick(2, 136.0f, GROUND_Y - 25, false, true);
    setupBrick(3, 215.0f, GROUND_Y - 22, true, false);
    setupBrick(4, 310.0f, GROUND_Y - 24, false, true);
    setupBrick(5, 415.0f, GROUND_Y - 22, true, false);
    setupBrick(6, 515.0f, GROUND_Y - 24, false, true);
    setupBrick(7, 625.0f, GROUND_Y - 22, true, false);

    setupPipe(0, 98.0f, 10);
    setupPipe(1, 185.0f, 12);
    setupPipe(2, 280.0f, 11);
    setupPipe(3, 385.0f, 13);
    setupPipe(4, 490.0f, 11);
    setupPipe(5, 600.0f, 13);

    spawnEnemy(0, 115.0f);
    spawnEnemy(1, 200.0f);
    spawnEnemy(2, 330.0f);
    spawnEnemy(3, 445.0f);
    spawnEnemy(4, 550.0f);
    spawnEnemy(5, 665.0f);

    spawnDuck(0, 155.0f);
    spawnDuck(1, 355.0f);
    spawnDuck(2, 575.0f);
  }

  void handleEncoder(int rot) {
    if (gameOver || stageCleared || rot == 0) return;
    facingRight = (rot > 0);
    posX = constrain(posX + (float)rot * 3.0f, 4.0f, (float)(SCREEN_W - playerW() - 4));
  }

  void jump() {
    if (gameOver || stageCleared) return;
    if (onGround) {
      velY = -3.75f;
      onGround = false;
      pendingSound = 1;
    }
  }

  void shootFireball(unsigned long now) {
    if (gameOver || stageCleared) return;
    for (int i = 0; i < FIREBALL_COUNT; i++) {
      if (!fireballs[i].active) {
        fireballs[i].active = true;
        fireballs[i].x = facingRight ? (posX + (float)playerW() + 1.0f) : (posX - 4.0f);
        fireballs[i].y = posY + (float)(playerH() / 2);
        fireballs[i].vx = facingRight ? 3.2f : -3.2f;
        fireballs[i].vy = -1.0f;
        pendingSound = 5;
        (void)now;
        return;
      }
    }
  }

  uint8_t consumeSoundEvent() {
    uint8_t ev = pendingSound;
    pendingSound = 0;
    return ev;
  }

  bool isOverPit(float x, float w) const {
    float center = x + (w * 0.5f);
    return (center > pitGapX + 2.0f) && (center < pitGapX + (float)pitGapW - 2.0f);
  }

  bool isBlockedRightByPipe(float nx, int pw, float py, int ph) const {
    float pBottom = py + (float)ph;
    for (int i = 0; i < PIPE_COUNT; i++) {
      int pipeTopY = GROUND_Y - pipes[i].h;
      if (pBottom > (float)(pipeTopY + 2)) {
        if (nx + (float)pw > pipes[i].x && posX + (float)pw <= pipes[i].x + 2.5f) {
          return true;
        }
      }
    }
    return false;
  }

  bool isBlockedLeftByPipe(float nx, float py, int ph) const {
    float pBottom = py + (float)ph;
    for (int i = 0; i < PIPE_COUNT; i++) {
      int pipeTopY = GROUND_Y - pipes[i].h;
      float pipeRight = pipes[i].x + (float)pipes[i].w;
      if (pBottom > (float)(pipeTopY + 2)) {
        if (nx < pipeRight && posX >= pipeRight - 2.5f) {
          return true;
        }
      }
    }
    return false;
  }

  bool hitsPipeWall(float x, float w, float entityY, float entityH) const {
    float eBot = entityY + entityH;
    for (int i = 0; i < PIPE_COUNT; i++) {
      int pipeTopY = GROUND_Y - pipes[i].h;
      if (eBot > (float)(pipeTopY + 2)) {
        float pLeft = pipes[i].x;
        float pRight = pipes[i].x + (float)pipes[i].w;
        if ((x + w) > pLeft && x < pRight) {
          return true;
        }
      }
    }
    return false;
  }

  void takeHitOrShrink(unsigned long now) {
    if (now < invulnUntil) return;
    if (isBig) {
      isBig = false;
      lives = max(1, lives - 1);
      posY = (float)(GROUND_Y - SMALL_H);
      velY = -1.8f;
      onGround = false;
      invulnUntil = now + 1300;
      pendingSound = 4;
    } else {
      lives = max(0, lives - 1);
      if (lives > 0) {
        posX = 20.0f;
        posY = (float)(GROUND_Y - SMALL_H);
        velY = 0.0f;
        invulnUntil = now + 1400;
        pendingSound = 4;
      } else {
        gameOver = true;
        pendingSound = 4;
        saveBestIfNeeded();
      }
    }
  }

  void update(unsigned long now, float ax, float ay, float az, bool imuOk) {
    if (gameOver || stageCleared) return;

    if (now - lastStepMs < 20) return;
    unsigned long dtMs = now - lastStepMs;
    lastStepMs = now;
    if (dtMs > 80) dtMs = 80;
    float dt = (float)dtMs / 30.0f;

    int pw = playerW();
    int ph = playerH();

    // Z-axis tilt (az) steers left/right on vertical mount; right = +deltaAz, left = -deltaAz
    int tiltDir = 0;
    float tiltMag = 0.0f;
    if (imuOk) {
      if (!calibrated) {
        calibrate(ax, ay, az, true);
      }
      float deltaAz = (az - baseAz) * tiltSign;
      float deadzone = (fabsf(az) > 2.5f) ? 1.85f : 0.32f;
      float normScale = (deadzone > 1.0f) ? 5.5f : 0.75f;

      if (fabsf(deltaAz) > deadzone) {
        tiltDir = (deltaAz > 0.0f) ? 1 : -1;
        tiltMag = constrain((fabsf(deltaAz) - deadzone) / normScale, 0.25f, 1.0f);
        facingRight = (tiltDir > 0);
      }
    }
    (void)ax;
    (void)ay;

    float worldScroll = 0.0f;
    if (tiltDir < 0) {
      float nx = max(4.0f, posX - tiltMag * 2.4f * dt);
      if (!isBlockedLeftByPipe(nx, posY, ph)) {
        posX = nx;
      }
    } else if (tiltDir > 0) {
      float stepX = tiltMag * 2.4f * dt;
      float nx = posX + stepX;
      if (!isBlockedRightByPipe(nx, pw, posY, ph)) {
        if (nx <= 64.0f) {
          posX = nx;
        } else {
          posX = 64.0f;
          worldScroll = stepX;
        }
      }
    }

    if (worldScroll > 0.0f) {
      flagpoleX -= worldScroll;
      pitGapX -= worldScroll;
      if (pitGapX + (float)pitGapW < 0.0f) {
        nextSpawnCounter++;
        pitGapX = (float)SCREEN_W + (float)random(42, 72);
        pitGapW = (nextSpawnCounter % 3 == 0) ? 15 : 12;
      }

      for (int i = 0; i < PIPE_COUNT; i++) {
        pipes[i].x -= worldScroll;
      }

      for (int i = 0; i < BRICK_COUNT; i++) {
        bricks[i].x -= worldScroll;
      }
    }

    if ((posX + (float)pw) >= flagpoleX) {
      stageCleared = true;
      score += 5;
      pendingSound = 6;
      saveBestIfNeeded();
      return;
    }

    for (int i = 0; i < BRICK_COUNT; i++) {
      if (bricks[i].bumpOffset > 0.0f) {
        bricks[i].bumpOffset = max(0.0f, bricks[i].bumpOffset - 0.35f * dt);
      }
    }

    for (int i = 0; i < DEBRIS_COUNT; i++) {
      if (!debris[i].active) continue;
      debris[i].x += debris[i].vx * dt;
      debris[i].vy += 0.25f * dt;
      debris[i].y += debris[i].vy * dt;
      if (debris[i].y > (float)SCREEN_H || debris[i].x < -4.0f || debris[i].x > (float)(SCREEN_W + 4)) {
        debris[i].active = false;
      }
    }

    float prevBottom = posY + (float)ph;
    float prevTop = posY;

    const float gravity = 0.24f;
    velY = min(4.1f, velY + gravity * dt);
    posY += velY * dt;

    if (posY < (float)PLAY_TOP) {
      posY = (float)PLAY_TOP;
      if (velY < 0.0f) velY = 0.2f;
    }

    float currBottom = posY + (float)ph;
    float currTop = posY;
    bool landed = false;

    for (int i = 0; i < BRICK_COUNT; i++) {
      if (!bricks[i].active) continue;
      bool overlapX = (posX + pw - 1 > bricks[i].x) &&
                      (posX + 1 < bricks[i].x + (float)bricks[i].w);
      if (!overlapX) continue;

      float brickTop = (float)bricks[i].y - bricks[i].bumpOffset;
      float brickBot = brickTop + (float)bricks[i].h;

      if (velY < 0.0f && prevTop >= brickBot - 1.5f && currTop <= brickBot) {
        posY = brickBot;
        velY = 0.4f;

        if (bricks[i].isQuestion) {
          bricks[i].bumpOffset = 2.5f;
          if (!bricks[i].used) {
            bricks[i].used = true;
            mushroom.active = true;
            mushroom.x = bricks[i].x + 2.0f;
            mushroom.y = max((float)(PLAY_TOP + 2), brickTop - 6.0f);
            mushroom.vx = -1.15f;
            mushroom.vy = -1.2f;
          }
        } else {
          bricks[i].active = false;
          spawnDebris(bricks[i].x + (float)(bricks[i].w / 2), brickTop + (float)(bricks[i].h / 2));
          score += 1;
          pendingSound = 2;
          saveBestIfNeeded();
        }
      } else if (velY >= 0.0f && prevBottom <= brickTop + 3.5f && currBottom >= brickTop) {
        posY = brickTop - (float)ph;
        velY = 0.0f;
        landed = true;
      }
    }

    for (int i = 0; i < PIPE_COUNT; i++) {
      int pipeTopY = GROUND_Y - pipes[i].h;
      bool overlapX = (posX + pw - 1 > pipes[i].x) &&
                      (posX + 1 < pipes[i].x + (float)pipes[i].w);
      if (!overlapX) continue;

      if (velY >= 0.0f && prevBottom <= (float)pipeTopY + 3.5f && currBottom >= (float)pipeTopY) {
        posY = (float)(pipeTopY - ph);
        velY = 0.0f;
        landed = true;
      }
    }

    if (!landed && currBottom >= (float)GROUND_Y) {
      if (isOverPit(posX, (float)pw)) {
        if (posY > (float)(SCREEN_H - 2)) {
          isBig = false;
          lives = 0;
          gameOver = true;
          pendingSound = 4;
          saveBestIfNeeded();
          return;
        }
      } else {
        posY = (float)(GROUND_Y - ph);
        velY = 0.0f;
        landed = true;
      }
    }
    onGround = landed;

    float pCx = posX + (pw * 0.5f);
    float pCy = posY + (ph * 0.5f);
    for (int i = 0; i < BRICK_COUNT; i++) {
      if (bricks[i].active && bricks[i].hasCoin && !bricks[i].coinCollected) {
        float coinX = bricks[i].x + (float)(bricks[i].w / 2);
        float coinY = (float)bricks[i].y - bricks[i].bumpOffset - 5.0f;
        if (fabsf(pCx - coinX) < 7.0f && fabsf(pCy - coinY) < 8.0f) {
          bricks[i].coinCollected = true;
          score += 1;
          pendingSound = 2;
          saveBestIfNeeded();
        }
      }
    }

    if (mushroom.active) {
      float nextMx = mushroom.x + (mushroom.vx - worldScroll) * dt;
      if (hitsPipeWall(nextMx, 6.0f, mushroom.y, 6.0f)) {
        mushroom.vx = -mushroom.vx;
      } else {
        mushroom.x = nextMx;
      }
      mushroom.vy = min(3.2f, mushroom.vy + 0.22f * dt);
      mushroom.y += mushroom.vy * dt;
      if (mushroom.y < (float)PLAY_TOP) mushroom.y = (float)PLAY_TOP;
      if (mushroom.y + 6.0f >= (float)GROUND_Y) {
        mushroom.y = (float)(GROUND_Y - 6);
        mushroom.vy = 0.0f;
      }
      if (mushroom.x < -8.0f || mushroom.x > (float)(SCREEN_W + 12)) {
        mushroom.active = false;
      } else if (fabsf(pCx - (mushroom.x + 3.0f)) < (float)(pw / 2 + 4) &&
                 fabsf(pCy - (mushroom.y + 3.0f)) < (float)(ph / 2 + 4)) {
        mushroom.active = false;
        isBig = true;
        lives = min(3, lives + 1);
        posY = max((float)PLAY_TOP, (float)(GROUND_Y - BIG_H));
        score += 3;
        pendingSound = 6;
        saveBestIfNeeded();
      }
    }

    for (int f = 0; f < FIREBALL_COUNT; f++) {
      if (!fireballs[f].active) continue;
      fireballs[f].x += fireballs[f].vx * dt;
      fireballs[f].vy = min(3.5f, fireballs[f].vy + 0.24f * dt);
      fireballs[f].y += fireballs[f].vy * dt;

      if (fireballs[f].y < (float)PLAY_TOP) {
        fireballs[f].y = (float)PLAY_TOP;
        fireballs[f].vy = 0.8f;
      }
      if (fireballs[f].y + 3.0f >= (float)GROUND_Y && !isOverPit(fireballs[f].x, 3.0f)) {
        fireballs[f].y = (float)(GROUND_Y - 3);
        fireballs[f].vy = -2.0f;
      }
      if (fireballs[f].x < -6.0f || fireballs[f].x > (float)(SCREEN_W + 6) || fireballs[f].y > (float)SCREEN_H) {
        fireballs[f].active = false;
        continue;
      }

      bool hitSomething = false;
      for (int e = 0; e < ENEMY_COUNT; e++) {
        if (!enemies[e].alive) continue;
        if (fireballs[f].x + 3.0f >= enemies[e].x && fireballs[f].x <= enemies[e].x + 6.0f &&
            fireballs[f].y + 3.0f >= enemies[e].y && fireballs[f].y <= enemies[e].y + 6.0f) {
          enemies[e].alive = false;
          score += 2;
          pendingSound = 3;
          saveBestIfNeeded();
          hitSomething = true;
          break;
        }
      }
      if (!hitSomething) {
        for (int d = 0; d < DUCK_COUNT; d++) {
          if (!ducks[d].alive) continue;
          if (fireballs[f].x + 3.0f >= ducks[d].x && fireballs[f].x <= ducks[d].x + 7.0f &&
              fireballs[f].y + 3.0f >= ducks[d].y && fireballs[f].y <= ducks[d].y + 6.0f) {
            ducks[d].rolling = true;
            ducks[d].rollVx = (fireballs[f].vx >= 0.0f) ? 3.1f : -3.1f;
            score += 2;
            pendingSound = 3;
            saveBestIfNeeded();
            hitSomething = true;
            break;
          }
        }
      }
      if (hitSomething) {
        fireballs[f].active = false;
      }
    }

    for (int i = 0; i < ENEMY_COUNT; i++) {
      if (!enemies[i].alive) {
        if (worldScroll > 0.0f) enemies[i].x -= worldScroll;
        continue;
      }

      float nextEx = enemies[i].x + (enemies[i].vx - worldScroll) * dt;
      if (hitsPipeWall(nextEx, 6.0f, enemies[i].y, 6.0f)) {
        enemies[i].vx = -enemies[i].vx;
        enemies[i].x += (enemies[i].vx - worldScroll) * dt;
      } else {
        enemies[i].x = nextEx;
      }

      float eLeft = enemies[i].x;
      float eRight = enemies[i].x + 6.0f;
      float eTop = enemies[i].y;
      float eBot = enemies[i].y + 6.0f;

      bool hitX = (posX + pw - 1 >= eLeft) && (posX + 1 <= eRight);
      bool hitY = (currBottom >= eTop) && (posY <= eBot);

      if (hitX && hitY) {
        if (velY >= 0.0f && prevBottom <= eTop + 4.5f) {
          enemies[i].alive = false;
          posY = max((float)PLAY_TOP, eTop - (float)ph);
          velY = -3.1f;
          onGround = false;
          score += 2;
          pendingSound = 3;
          saveBestIfNeeded();
        } else {
          takeHitOrShrink(now);
          if (gameOver) return;
        }
      }
    }

    for (int d = 0; d < DUCK_COUNT; d++) {
      if (!ducks[d].alive) {
        if (worldScroll > 0.0f) ducks[d].x -= worldScroll;
        continue;
      }

      if (ducks[d].rolling) {
        float nextDx = ducks[d].x + (ducks[d].rollVx - worldScroll) * dt;
        if (hitsPipeWall(nextDx, 6.0f, ducks[d].y, 6.0f)) {
          ducks[d].rollVx = -ducks[d].rollVx;
          ducks[d].x += (ducks[d].rollVx - worldScroll) * dt;
        } else {
          ducks[d].x = nextDx;
        }

        if (ducks[d].x < -12.0f || ducks[d].x > (float)(SCREEN_W + 20)) {
          ducks[d].alive = false;
          continue;
        }

        for (int e = 0; e < ENEMY_COUNT; e++) {
          if (!enemies[e].alive) continue;
          if (ducks[d].x + 6.0f >= enemies[e].x && ducks[d].x <= enemies[e].x + 6.0f &&
              fabsf(ducks[d].y - enemies[e].y) < 6.0f) {
            enemies[e].alive = false;
            score += 2;
            pendingSound = 3;
            saveBestIfNeeded();
          }
        }
      } else {
        float nextDx = ducks[d].x + (ducks[d].vx - worldScroll) * dt;
        if (hitsPipeWall(nextDx, 6.0f, ducks[d].y, 6.0f)) {
          ducks[d].vx = -ducks[d].vx;
          ducks[d].x += (ducks[d].vx - worldScroll) * dt;
        } else {
          ducks[d].x = nextDx;
        }
      }

      float dLeft = ducks[d].x;
      float dRight = ducks[d].x + 6.0f;
      float dTop = ducks[d].y;
      float dBot = ducks[d].y + 6.0f;

      bool hitX = (posX + pw - 1 >= dLeft) && (posX + 1 <= dRight);
      bool hitY = (currBottom >= dTop) && (posY <= dBot);

      if (hitX && hitY) {
        if (velY >= 0.0f && prevBottom <= dTop + 4.5f) {
          ducks[d].rolling = true;
          ducks[d].rollVx = facingRight ? 3.1f : -3.1f;
          posY = max((float)PLAY_TOP, dTop - (float)ph);
          velY = -3.0f;
          onGround = false;
          score += 2;
          pendingSound = 3;
          saveBestIfNeeded();
        } else if (!ducks[d].rolling) {
          takeHitOrShrink(now);
          if (gameOver) return;
        }
      }
    }
  }

  void drawHumanMario(Adafruit_SSD1306 &disp, int x, int y, unsigned long now) const {
    if (now < invulnUntil && (((now / 80) % 2) == 0)) return;

    int w = playerW();
    int h = playerH();
    int stride = onGround ? (int)roundf(sinf((float)now * 0.022f) * 1.5f) : 1;

    disp.fillRect(x - 1, y - 1, w + 2, h + 2, SSD1306_WHITE);

    if (!isBig) {
      disp.fillRect(x + 1, y, 5, 3, SSD1306_BLACK);
      if (facingRight) {
        disp.drawFastHLine(x + 4, y + 1, 3, SSD1306_BLACK);
      } else {
        disp.drawFastHLine(x, y + 1, 3, SSD1306_BLACK);
      }
      disp.fillRect(x + 1, y + 4, 5, 3, SSD1306_BLACK);
      disp.drawPixel(x, y + 4 + (stride > 0 ? 1 : 0), SSD1306_BLACK);
      disp.drawPixel(x + 6, y + 4 + (stride < 0 ? 1 : 0), SSD1306_BLACK);
      disp.drawFastVLine(x + 2, y + 7, (stride > 0 && onGround) ? 3 : 2, SSD1306_BLACK);
      disp.drawFastVLine(x + 4, y + 7, (stride < 0 && onGround) ? 3 : 2, SSD1306_BLACK);
    } else {
      disp.fillRect(x + 1, y, 6, 4, SSD1306_BLACK);
      if (facingRight) {
        disp.drawFastHLine(x + 5, y + 1, 3, SSD1306_BLACK);
      } else {
        disp.drawFastHLine(x, y + 1, 3, SSD1306_BLACK);
      }
      disp.fillRect(x + 1, y + 5, 6, 3, SSD1306_BLACK);
      disp.drawFastVLine(x, y + 5 + (stride > 0 ? 1 : 0), 2, SSD1306_BLACK);
      disp.drawFastVLine(x + 7, y + 5 + (stride < 0 ? 1 : 0), 2, SSD1306_BLACK);
      disp.drawFastVLine(x + 2, y + 8, (stride > 0 && onGround) ? 5 : 4, SSD1306_BLACK);
      disp.drawFastVLine(x + 5, y + 8, (stride < 0 && onGround) ? 5 : 4, SSD1306_BLACK);
    }
  }

  void drawDuck(Adafruit_SSD1306 &disp, const Duck &d, unsigned long now) const {
    if (!d.alive) return;
    int x = (int)roundf(d.x);
    int y = (int)roundf(d.y);

    if (d.rolling) {
      int cx = x + 3;
      int cy = y + 3;
      disp.fillCircle(cx, cy, 3, SSD1306_WHITE);
      disp.drawCircle(cx, cy, 3, SSD1306_BLACK);
      int spinPhase = (int)((now / 60) % 4);
      if (spinPhase == 0 || spinPhase == 2) {
        disp.drawFastHLine(cx - 2, cy, 5, SSD1306_BLACK);
      } else {
        disp.drawFastVLine(cx, cy - 2, 5, SSD1306_BLACK);
      }
      return;
    }

    disp.fillRect(x - 1, y - 1, 8, 8, SSD1306_WHITE);
    disp.fillRect(x + 1, y, 4, 3, SSD1306_BLACK);
    disp.drawFastHLine(x + 5, y + 1, 2, SSD1306_BLACK);
    disp.fillRect(x, y + 3, 6, 3, SSD1306_BLACK);
    disp.drawPixel(x + 3, y + 1, SSD1306_WHITE);
  }

  void drawFlagpole(Adafruit_SSD1306 &disp, int fx) const {
    if (fx < -8 || fx >= SCREEN_W + 4) return;
    int topY = PLAY_TOP + 3;
    disp.drawFastVLine(fx, topY, GROUND_Y - topY, SSD1306_WHITE);
    disp.fillCircle(fx, topY, 2, SSD1306_WHITE);
    disp.fillRect(fx - 7, topY + 2, 7, 5, SSD1306_WHITE);
    disp.drawFastHLine(fx - 5, topY + 4, 4, SSD1306_BLACK);
  }

  void drawMarioBrick(Adafruit_SSD1306 &disp, const Brick &b) const {
    if (!b.active) return;
    int bx = (int)roundf(b.x);
    int by = max(PLAY_TOP, b.y - (int)roundf(b.bumpOffset));
    if (!b.isQuestion) {
      disp.fillRect(bx, by, b.w, b.h, SSD1306_WHITE);
      disp.drawFastHLine(bx, by + (b.h / 2), b.w, SSD1306_BLACK);
      disp.drawFastVLine(bx + (b.w / 2), by, b.h / 2, SSD1306_BLACK);
      disp.drawFastVLine(bx + (b.w / 4), by + (b.h / 2), b.h - (b.h / 2), SSD1306_BLACK);
    } else if (!b.used) {
      disp.fillRect(bx, by, b.w, b.h, SSD1306_WHITE);
      disp.drawRect(bx + 1, by + 1, b.w - 2, b.h - 2, SSD1306_BLACK);
      disp.drawPixel(bx + (b.w / 2), by + 2, SSD1306_BLACK);
      disp.drawPixel(bx + (b.w / 2), by + 4, SSD1306_BLACK);
    } else {
      disp.drawRect(bx, by, b.w, b.h, SSD1306_WHITE);
    }
  }

  void drawMarioPipe(Adafruit_SSD1306 &disp, const Pipe &p) const {
    int px = (int)roundf(p.x);
    int topY = max(PLAY_TOP, GROUND_Y - p.h);
    int lipH = 4;
    disp.fillRect(px + 1, topY + lipH, p.w - 2, max(0, GROUND_Y - (topY + lipH)), SSD1306_WHITE);
    disp.drawFastVLine(px + 3, topY + lipH, max(0, GROUND_Y - (topY + lipH)), SSD1306_BLACK);
    disp.fillRect(px - 1, topY, p.w + 2, lipH, SSD1306_WHITE);
    disp.drawRect(px - 1, topY, p.w + 2, lipH, SSD1306_BLACK);
  }

  void drawCoin(Adafruit_SSD1306 &disp, int cx, int cy, unsigned long now) const {
    if (cy < PLAY_TOP) return;
    if (((now / 160) % 2) == 1) {
      disp.drawFastVLine(cx, cy - 2, 5, SSD1306_WHITE);
    } else {
      disp.drawRect(cx - 2, cy - 2, 5, 5, SSD1306_WHITE);
      disp.drawPixel(cx, cy, SSD1306_WHITE);
    }
  }

  void drawMushroom(Adafruit_SSD1306 &disp, int x, int y) const {
    disp.fillRect(x - 1, y - 1, 8, 8, SSD1306_WHITE);
    disp.fillRect(x, y, 6, 4, SSD1306_BLACK);
    disp.drawPixel(x + 1, y + 1, SSD1306_WHITE);
    disp.drawPixel(x + 4, y + 1, SSD1306_WHITE);
    disp.fillRect(x + 2, y + 4, 2, 2, SSD1306_BLACK);
  }

  void drawWalker(Adafruit_SSD1306 &disp, int x, int y, unsigned long now) const {
    int step = (((now / 140) % 2) == 0) ? 0 : 1;
    disp.fillRect(x - 1, y - 1, 8, 8, SSD1306_WHITE);
    disp.fillRect(x, y, 6, 4, SSD1306_BLACK);
    disp.drawPixel(x + 1, y + 1, SSD1306_WHITE);
    disp.drawPixel(x + 4, y + 1, SSD1306_WHITE);
    disp.fillRect(x + (step ? 0 : 1), y + 4, 2, 2, SSD1306_BLACK);
    disp.fillRect(x + (step ? 4 : 3), y + 4, 2, 2, SSD1306_BLACK);
  }

  void render(Adafruit_SSD1306 &disp, unsigned long now) {
    char badge[14];
    snprintf(badge, sizeof(badge), "L%d S:%d", lives, score);
    drawYellowHeader(disp, isBig ? "MARIO+" : "MARIO", badge);

    int pitStart = (int)roundf(pitGapX);
    for (int gx = 0; gx < SCREEN_W; gx++) {
      if (gx >= pitStart && gx < pitStart + pitGapW) continue;
      disp.drawFastHLine(gx, GROUND_Y, 1, SSD1306_WHITE);
      if ((gx % 4) != 0) {
        disp.drawFastVLine(gx, GROUND_Y + 1, SCREEN_H - GROUND_Y - 1, SSD1306_WHITE);
      }
    }

    drawFlagpole(disp, (int)roundf(flagpoleX));

    for (int i = 0; i < PIPE_COUNT; i++) {
      if (pipes[i].x + (float)pipes[i].w + 2.0f < 0.0f || pipes[i].x - 2.0f >= (float)SCREEN_W) continue;
      drawMarioPipe(disp, pipes[i]);
    }

    for (int i = 0; i < BRICK_COUNT; i++) {
      if (!bricks[i].active) continue;
      if (bricks[i].x + (float)bricks[i].w < 0.0f || bricks[i].x >= (float)SCREEN_W) continue;
      drawMarioBrick(disp, bricks[i]);
      if (bricks[i].hasCoin && !bricks[i].coinCollected) {
        drawCoin(disp, (int)roundf(bricks[i].x) + bricks[i].w / 2,
                 bricks[i].y - (int)roundf(bricks[i].bumpOffset) - 5, now);
      }
    }

    for (int i = 0; i < DEBRIS_COUNT; i++) {
      if (!debris[i].active) continue;
      int dx = (int)roundf(debris[i].x);
      int dy = (int)roundf(debris[i].y);
      if (dy >= PLAY_TOP && dy < SCREEN_H && dx >= 0 && dx < SCREEN_W) {
        disp.fillRect(dx, dy, 2, 2, SSD1306_WHITE);
      }
    }

    if (mushroom.active) {
      drawMushroom(disp, (int)roundf(mushroom.x), (int)roundf(mushroom.y));
    }

    for (int i = 0; i < FIREBALL_COUNT; i++) {
      if (!fireballs[i].active) continue;
      int fx = (int)roundf(fireballs[i].x);
      int fy = (int)roundf(fireballs[i].y);
      if (fy >= PLAY_TOP) {
        disp.fillRect(fx, fy, 3, 3, SSD1306_WHITE);
      }
    }

    for (int i = 0; i < ENEMY_COUNT; i++) {
      if (!enemies[i].alive) continue;
      if (enemies[i].x + 8.0f < 0.0f || enemies[i].x >= (float)SCREEN_W) continue;
      drawWalker(disp, (int)roundf(enemies[i].x), (int)roundf(enemies[i].y), now);
    }

    for (int d = 0; d < DUCK_COUNT; d++) {
      if (!ducks[d].alive) continue;
      if (ducks[d].x + 8.0f < 0.0f || ducks[d].x >= (float)SCREEN_W) continue;
      drawDuck(disp, ducks[d], now);
    }

    drawHumanMario(disp, (int)roundf(posX), (int)roundf(posY), now);

    if (stageCleared) {
      disp.fillRect(4, 19, 120, 41, SSD1306_BLACK);
      disp.drawRect(4, 19, 120, 41, SSD1306_WHITE);
      disp.setTextSize(1);
      disp.setTextColor(SSD1306_WHITE);
      disp.setCursor(10, 23);
      disp.print("LEVEL COMING SOON.");
      disp.setCursor(10, 35);
      disp.print("LIKE FOLLOW & SUB");
      disp.setCursor(37, 47);
      disp.print("tinkrwave");
    } else if (gameOver) {
      disp.fillRect(18, 22, 92, 30, SSD1306_BLACK);
      disp.drawRect(18, 22, 92, 30, SSD1306_WHITE);
      disp.setTextSize(1);
      disp.setTextColor(SSD1306_WHITE);
      disp.setCursor(34, 25);
      disp.print("GAME OVER");
      disp.setCursor(22, 38);
      disp.printf("S:%d B:%d RETRY", score, bestScore);
    }
  }
};