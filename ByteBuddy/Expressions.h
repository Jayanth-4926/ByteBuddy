#ifndef EXPRESSIONS_H
#define EXPRESSIONS_H

#include <math.h>
#include "Display.h"

enum EyeStyle {
  STYLE_SQUARE = 0,
  STYLE_ROUND,
  STYLE_NARROW,
  STYLE_WIDE,
  STYLE_COUNT
};

enum Expression {
  EXPR_NORMAL = 0,
  EXPR_HAPPY,
  EXPR_SAD,
  EXPR_ANGRY,
  EXPR_FOCUS,
  EXPR_SLEEPY,
  EXPR_COUNT
};

enum BlinkState {
  BLINK_NONE = 0,
  BLINK_CLOSING,
  BLINK_OPENING
};

struct EyeDimensions {
  int width;
  int height;
  int radius;
};

const EyeDimensions STYLE_SPECS[STYLE_COUNT] = {
  {28, 30,  6},  // STYLE_SQUARE
  {28, 28, 14},  // STYLE_ROUND
  {18, 32,  6},  // STYLE_NARROW
  {36, 22,  7}   // STYLE_WIDE
};

const char* STYLE_NAMES[STYLE_COUNT] = {
  "Square", "Round", "Narrow", "Wide"
};

const char* EXPR_NAMES[EXPR_COUNT] = {
  "Normal", "Happy", "Sad", "Angry", "Focus", "Sleepy"
};

const int EYE_CENTER_X = 64;
const int EYE_CENTER_Y = 32;
const int EYE_SPACING_HALF = 23;

// Configurable appearance settings
EyeStyle currentStyle    = STYLE_SQUARE;
Expression preferredExpr = EXPR_NORMAL;
bool mixedExprMode       = false;
float animSpeed          = 0.22f;

// Active runtime eye state
Expression activeExpr          = EXPR_NORMAL;
Expression mixedCurrentExpr    = EXPR_NORMAL;
unsigned long nextMixedExprMs  = 0;
float curOffsetX      = 0.0f;
float curOffsetY      = 0.0f;
float targetOffsetX   = 0.0f;
float targetOffsetY   = 0.0f;
float curOpenness     = 0.05f;
float targetOpenness  = 1.0f;

BlinkState blinkState       = BLINK_NONE;
float blinkFactor           = 1.0f;
unsigned long nextBlinkTime = 0;
unsigned long nextGazeTime  = 0;

bool wakeupActive          = false;
unsigned long wakeupStart  = 0;

bool reactionActive        = false;
unsigned long reactionEnd  = 0;
bool reactionBounce        = false;
bool reactionShake         = false;
bool reactionCry           = false;

bool sleepModeActive       = false;

float smoothApproach(float current, float target, float factor) {
  float diff = target - current;
  if (fabs(diff) < 0.15f) return target;
  return current + diff * factor;
}

void drawAngledTopMask(int leftX, int topY, int width, int dropHeight, bool cutLeftCorner) {
  int xLeft  = leftX - 1;
  int xRight = leftX + width + 1;
  int yTop   = topY - 1;
  int dropX  = cutLeftCorner ? xLeft : xRight;
  display.fillTriangle(xLeft, yTop, xRight, yTop, dropX, topY + dropHeight, SSD1306_BLACK);
}

void drawSingleEye(int centerX, int centerY, EyeStyle style, Expression expr, float openness, bool isLeftEye, float scale = 1.0f) {
  EyeDimensions spec = STYLE_SPECS[style];
  int w = max(6, (int)round(spec.width * scale));
  int h = max(3, (int)round(spec.height * scale * openness));
  int baseR = (int)round(spec.radius * scale);
  int r = (h <= 6) ? 1 : min(baseR, min(w, h) / 2);

  int leftX   = centerX - (w / 2);
  int topY    = centerY - (h / 2);
  int bottomY = topY + h;

  display.fillRoundRect(leftX, topY, w, h, r, SSD1306_WHITE);

  // Skip sculpting masks when eye is nearly closed (clean blink/sleep line)
  if (h <= 6) return;

  switch (expr) {
    case EXPR_NORMAL:
      break;

    case EXPR_HAPPY: {
      int maskRadius  = (w / 2) + (scale < 0.75f ? 1 : 2);
      int blackTopY   = centerY - (h / 6);
      int maskCenterY = blackTopY + maskRadius;
      display.fillCircle(centerX, maskCenterY, maskRadius, SSD1306_BLACK);
      display.fillRect(leftX - 1, blackTopY + (maskRadius / 2), w + 2, h, SSD1306_BLACK);
      break;
    }

    case EXPR_SAD:
      drawAngledTopMask(leftX, topY, w, (h * 45) / 100, isLeftEye);
      break;

    case EXPR_ANGRY:
      drawAngledTopMask(leftX, topY, w, (h * 45) / 100, !isLeftEye);
      break;

    case EXPR_FOCUS: {
      int topCut    = (h * 28) / 100;
      int bottomCut = (h * 16) / 100;
      display.fillRect(leftX - 1, topY - 1, w + 2, topCut + 1, SSD1306_BLACK);
      display.fillRect(leftX - 1, bottomY - bottomCut, w + 2, bottomCut + 1, SSD1306_BLACK);
      break;
    }

    case EXPR_SLEEPY: {
      int topCut = (h * 58) / 100;
      display.fillRect(leftX - 1, topY - 1, w + 2, topCut + 1, SSD1306_BLACK);
      break;
    }

    default:
      break;
  }
}

void drawMiniEyes(int centerX, int centerY, Expression expr, unsigned long now) {
  // Subtle periodic blink even in mini mode
  unsigned long cycle = now % 3800;
  float openAmt = (cycle > 3680) ? 0.15f : 1.0f;
  float bounceY = (expr == EXPR_HAPPY) ? sinf(now * 0.012f) * 1.5f : 0.0f;
  int y = centerY + (int)round(bounceY);

  drawSingleEye(centerX - 11, y, currentStyle, expr, openAmt, true, 0.50f);
  drawSingleEye(centerX + 11, y, currentStyle, expr, openAmt, false, 0.50f);
}

void triggerBlinkNow() {
  if (blinkState == BLINK_NONE) {
    blinkState = BLINK_CLOSING;
  }
}

void triggerWakeUp(unsigned long now) {
  sleepModeActive = false;
  reactionActive  = false;
  reactionBounce  = false;
  reactionShake   = false;
  reactionCry     = false;
  wakeupActive    = true;
  wakeupStart     = now;
  activeExpr      = EXPR_SLEEPY;
  curOpenness     = 0.05f;
  targetOpenness  = 0.72f;
  targetOffsetX   = 0;
  targetOffsetY   = 0;
  blinkFactor     = 1.0f;
  blinkState      = BLINK_NONE;
}

void setSleepMode(bool sleep, unsigned long now) {
  if (sleep) {
    sleepModeActive = true;
    wakeupActive    = false;
    reactionActive  = false;
    reactionBounce  = false;
    reactionShake   = false;
    reactionCry     = false;
    activeExpr      = EXPR_SLEEPY;
    targetOpenness  = 0.05f;
    targetOffsetX   = 0;
    targetOffsetY   = 5;
  } else {
    triggerWakeUp(now);
  }
}

bool isSleepingMode() {
  return sleepModeActive;
}

void triggerEyeReaction(Expression expr, int lookX, int lookY, unsigned long durationMs, bool bounce, unsigned long now, bool shake = false, bool cry = false) {
  if (sleepModeActive) return;
  wakeupActive   = false;
  reactionActive = true;
  reactionEnd    = now + durationMs;
  activeExpr     = expr;
  targetOffsetX  = lookX;
  targetOffsetY  = lookY;
  targetOpenness = 1.0f;
  reactionBounce = bounce;
  reactionShake  = shake;
  reactionCry    = cry;
  nextGazeTime   = now + durationMs + 500;
}

void initEyes(unsigned long now) {
  triggerWakeUp(now);
}

void updateEyes(unsigned long now) {
  // 1. Handle sleep mode
  if (sleepModeActive) {
    if (curOpenness > 0.25f) {
      activeExpr = EXPR_SLEEPY;
    } else {
      activeExpr = EXPR_NORMAL;
    }
    blinkFactor = 1.0f;
    return;
  }

  // 2. Handle wake-up sequence
  if (wakeupActive) {
    unsigned long elapsed = now - wakeupStart;
    if (elapsed > 900 && activeExpr == EXPR_SLEEPY) {
      activeExpr = mixedExprMode ? mixedCurrentExpr : preferredExpr;
      targetOpenness = 1.0f;
      triggerBlinkNow();
    }
    if (elapsed > 1900) {
      wakeupActive = false;
      nextBlinkTime = now + 1500;
      nextGazeTime  = now + 1000;
    }
  } else if (reactionActive) {
    // 3. Handle temporary reaction
    if (now >= reactionEnd) {
      reactionActive = false;
      reactionBounce = false;
      reactionShake  = false;
      reactionCry    = false;
      activeExpr = mixedExprMode ? mixedCurrentExpr : preferredExpr;
      targetOffsetX = 0;
      targetOffsetY = 0;
    }
  } else {
    // 4. Normal idle behaviour
    if (mixedExprMode) {
      if (now >= nextMixedExprMs) {
        Expression nextE = (Expression)random(0, EXPR_COUNT);
        if (nextE == mixedCurrentExpr) {
          nextE = (Expression)((nextE + 1) % EXPR_COUNT);
        }
        mixedCurrentExpr = nextE;
        nextMixedExprMs = now + random(3500, 6500);
        triggerBlinkNow();
      }
      activeExpr = mixedCurrentExpr;
    } else {
      activeExpr = preferredExpr;
    }
    targetOpenness = (activeExpr == EXPR_SLEEPY) ? 0.85f : 1.0f;

    if (now >= nextGazeTime) {
      int choice = random(0, 6);
      if (choice <= 1) {
        targetOffsetX = 0;   targetOffsetY = 0;
      } else if (choice == 2) {
        targetOffsetX = -10; targetOffsetY = -1;
      } else if (choice == 3) {
        targetOffsetX = 10;  targetOffsetY = -1;
      } else if (choice == 4) {
        targetOffsetX = -6;  targetOffsetY = 3;
      } else {
        targetOffsetX = 6;   targetOffsetY = -4;
      }
      nextGazeTime = now + random(1500, 3400);
    }
  }

  // 5. Natural random blinking
  float blinkStep = constrain(0.28f * (animSpeed / 0.22f), 0.12f, 0.45f);
  if (blinkState == BLINK_NONE) {
    if (!wakeupActive && activeExpr != EXPR_HAPPY && now >= nextBlinkTime) {
      blinkState = BLINK_CLOSING;
    }
  } else if (blinkState == BLINK_CLOSING) {
    blinkFactor -= blinkStep;
    if (blinkFactor <= 0.0f) {
      blinkFactor = 0.0f;
      blinkState = BLINK_OPENING;
    }
  } else if (blinkState == BLINK_OPENING) {
    blinkFactor += blinkStep;
    if (blinkFactor >= 1.0f) {
      blinkFactor = 1.0f;
      blinkState = BLINK_NONE;
      nextBlinkTime = now + random(2400, 5200);
    }
  }
}

void drawEyes(unsigned long now) {
  curOffsetX  = smoothApproach(curOffsetX, targetOffsetX, animSpeed);
  curOffsetY  = smoothApproach(curOffsetY, targetOffsetY, animSpeed);
  curOpenness = smoothApproach(curOpenness, targetOpenness, animSpeed * 0.7f);

  float extraX = 0.0f;
  float extraY = 0.0f;
  if (sleepModeActive && curOpenness < 0.15f) {
    extraY = sinf(now * 0.0028f) * 1.5f;  // Gentle breathing while asleep
  } else if (reactionBounce || activeExpr == EXPR_HAPPY) {
    extraY = sinf(now * 0.012f) * 2.5f;   // Playful bounce when happy
  }
  if (reactionShake) {
    extraX = ((now / 55) % 2 == 0) ? -2.0f : 2.0f;  // Grumpy shake when angry
  }

  float finalOpenness = curOpenness * blinkFactor;
  int eyeXOffset = (int)round(curOffsetX + extraX);
  int eyeY       = EYE_CENTER_Y + (int)round(curOffsetY + extraY);

  int leftEyeX  = EYE_CENTER_X - EYE_SPACING_HALF + eyeXOffset;
  int rightEyeX = EYE_CENTER_X + EYE_SPACING_HALF + eyeXOffset;

  drawSingleEye(leftEyeX,  eyeY, currentStyle, activeExpr, finalOpenness, true);
  drawSingleEye(rightEyeX, eyeY, currentStyle, activeExpr, finalOpenness, false);

  // Animated falling tear droplets when crying
  if (reactionCry && activeExpr == EXPR_SAD && finalOpenness > 0.4f) {
    int tearFall1 = (now / 55) % 12;
    int tearFall2 = (tearFall1 + 6) % 12;
    int baseTearY = eyeY + 11;
    display.fillRect(leftEyeX - 6,  min(60, baseTearY + tearFall1), 2, 3, SSD1306_WHITE);
    display.fillRect(leftEyeX + 4,  min(60, baseTearY + tearFall2), 2, 3, SSD1306_WHITE);
    display.fillRect(rightEyeX - 5, min(60, baseTearY + tearFall2), 2, 3, SSD1306_WHITE);
    display.fillRect(rightEyeX + 5, min(60, baseTearY + tearFall1), 2, 3, SSD1306_WHITE);
  }
}

#endif
