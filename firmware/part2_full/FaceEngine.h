#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "Config.h"

enum EyeExpression {
  EXPR_NORMAL,
  EXPR_HAPPY,
  EXPR_LOVED,
  EXPR_SHOCKED,
  EXPR_SLEEPY
};

void drawRetroEyeBlueZone(Adafruit_SSD1306 &disp, int x, int y, bool isBlink, int lookX, int lookY, EyeExpression expr, bool isRightEye) {
  x += lookX;
  int yShift = lookY;

  if (isBlink || expr == EXPR_SLEEPY) {
    disp.fillRoundRect(x + 2, y + 18, 20, 4, 2, SSD1306_BLACK);
    return;
  }

  if (expr == EXPR_HAPPY) {
    int hy = 38 + yShift;
    disp.fillCircle(x + 12, hy, 12, SSD1306_BLACK);
    disp.fillCircle(x + 12, hy + 6, 12, SSD1306_WHITE);
    return;
  }

  if (expr == EXPR_SHOCKED) {
    if (!isRightEye) {
      disp.fillRect(x,      11, 4, 2, SSD1306_WHITE);
      disp.fillRect(x + 4,   9, 4, 2, SSD1306_WHITE);
      disp.fillRect(x + 8,   7, 5, 2, SSD1306_WHITE);
      disp.fillRect(x + 13,  5, 5, 2, SSD1306_WHITE);
      disp.fillRect(x + 18,  4, 3, 2, SSD1306_WHITE);
    } else {
      disp.fillRect(x + 3,   4, 3, 2, SSD1306_WHITE);
      disp.fillRect(x + 6,   5, 5, 2, SSD1306_WHITE);
      disp.fillRect(x + 11,  7, 5, 2, SSD1306_WHITE);
      disp.fillRect(x + 16,  9, 4, 2, SSD1306_WHITE);
      disp.fillRect(x + 20, 11, 4, 2, SSD1306_WHITE);
    }

    int sy = 24;
    disp.fillRect(x + 2, sy + 5, 20, 14, SSD1306_BLACK);
    disp.fillRect(x + 3, sy + 2, 18, 20, SSD1306_BLACK);
    disp.fillRect(x + 4, sy,     16, 24, SSD1306_BLACK);
    disp.fillRect(x + 5, sy - 2, 14, 28, SSD1306_BLACK);
    disp.fillRect(x + 6, sy - 4, 12, 32, SSD1306_BLACK);
    disp.fillRect(x + 8, sy - 5,  8, 34, SSD1306_BLACK);

    disp.fillRect(x + 10, sy + 9,  4, 6, SSD1306_WHITE);
    disp.fillRect(x + 9,  sy + 10, 6, 4, SSD1306_WHITE);
  }
  else if (expr == EXPR_LOVED) {
    int ly = 26;
    disp.fillRect(x + 1, ly + 8, 22, 12, SSD1306_BLACK);
    disp.fillRect(x + 3, ly + 6, 18, 16, SSD1306_BLACK);
    disp.fillRect(x + 5, ly + 4, 14, 20, SSD1306_BLACK);

    disp.fillRect(x + 13, ly + 7, 4, 4, SSD1306_WHITE);

    int floatOffset = (millis() / 70) % 6;
    int hx = x + 7;
    int hy = 6 - floatOffset;

    if (hy >= 0) {
      disp.fillRect(hx + 1, hy,     3, 1, SSD1306_WHITE);
      disp.fillRect(hx + 6, hy,     3, 1, SSD1306_WHITE);
      disp.fillRect(hx,     hy + 1, 10, 2, SSD1306_WHITE);
      disp.fillRect(hx + 1, hy + 3, 8, 2, SSD1306_WHITE);
      disp.fillRect(hx + 2, hy + 5, 6, 1, SSD1306_WHITE);
      disp.fillRect(hx + 3, hy + 6, 4, 1, SSD1306_WHITE);
      disp.fillRect(hx + 4, hy + 7, 2, 1, SSD1306_WHITE);
    }
  }
  else {
    int ey = 22 + yShift;

    disp.fillRect(x + 5, ey,      15, 4, SSD1306_BLACK);
    disp.fillRect(x,     ey + 4,  25, 24, SSD1306_BLACK);
    disp.fillRect(x + 4, ey + 28, 17, 4, SSD1306_BLACK);
    disp.fillRect(x + 7, ey + 32, 11, 3, SSD1306_BLACK);

    disp.fillRect(x + 15, ey + 6, 4, 6, SSD1306_WHITE);
  }
}

void drawCenteredEyePair(Adafruit_SSD1306 &disp, bool isBlink, int lookX, int lookY, EyeExpression expr) {
  disp.clearDisplay();

  disp.fillRoundRect(19, BODY_Y, 36, 48, 8, SSD1306_WHITE);
  disp.fillRoundRect(75, BODY_Y, 37, 48, 8, SSD1306_WHITE);

  drawRetroEyeBlueZone(disp, 23, BODY_Y, isBlink, lookX, lookY, expr, false);
  drawRetroEyeBlueZone(disp, 80, BODY_Y, isBlink, lookX, lookY, expr, true);

  if (expr == EXPR_SLEEPY) {
    disp.setTextSize(1);
    disp.setTextColor(SSD1306_WHITE);
    disp.setCursor(102, 4);
    disp.print("zZz");
  }
}
