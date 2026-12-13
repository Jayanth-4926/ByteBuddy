#ifndef PET_MODE_H
#define PET_MODE_H

#include <math.h>
#include "Display.h"
#include "TouchControl.h"
#include "Expressions.h"

enum PetReaction {
  // Left Pad: 9 Cute & Affectionate Reactions
  PET_CUTE_SMILE = 0,
  PET_INNOCENT,
  PET_HEART_EYES,
  PET_KISS_HEART,
  PET_BLUSH,
  PET_WINK,
  PET_STARRY,
  PET_SINGING,
  PET_COZY,

  // Right Pad: 9 Tease, Silly & Dramatic Reactions
  PET_SURPRISED,
  PET_SIDE_EYE,
  PET_NERVOUS,
  PET_GRUMPY,
  PET_FURIOUS,
  PET_SAD_POUT,
  PET_CRYING,
  PET_DIZZY,
  PET_SLEEPY_YAWN,

  PET_COUNT
};

const char* PET_NAMES[PET_COUNT] = {
  "Cute Smile",
  "Innocent",
  "Heart Eyes",
  "Kiss Heart",
  "Blush",
  "Wink",
  "Starry",
  "Vibing",
  "Cozy",
  "Surprised!",
  "Side Eye",
  "Nervous",
  "Grumpy",
  "Furious!",
  "Sad Pout",
  "Crying",
  "Dizzy",
  "Sleepy"
};

PetReaction petReaction = PET_CUTE_SMILE;
int petCuteIdx  = 1;  // Start at Cute Smile on open, next Left tap goes to Innocent
int petDramaIdx = 9;  // Right tap starts at Surprised

unsigned long petReactStartMs = 0;
bool petSettledIdle = false;

// Smoothly interpolated animation parameters for silky transitions
float petCurX      = 0.0f;
float petCurY      = 0.0f;
float petTargetX   = 0.0f;
float petTargetY   = 0.0f;

float petCurOpenL    = 1.0f;
float petCurOpenR    = 1.0f;
float petTargetOpenL = 1.0f;
float petTargetOpenR = 1.0f;

// Natural blinking inside Pet Mode
BlinkState petBlinkState = BLINK_NONE;
float petBlinkFactor     = 1.0f;
unsigned long petNextBlinkMs = 0;

void configurePetTargets(PetReaction r) {
  petTargetX = 0.0f;
  petTargetY = 0.0f;
  petTargetOpenL = 1.0f;
  petTargetOpenR = 1.0f;

  switch (r) {
    case PET_CUTE_SMILE:
    case PET_COZY:
    case PET_SINGING:
    case PET_HEART_EYES:
      petTargetOpenL = 0.18f;
      petTargetOpenR = 0.18f;
      break;
    case PET_KISS_HEART:
    case PET_WINK:
      petTargetOpenL = 1.0f;
      petTargetOpenR = 0.15f;
      break;
    case PET_INNOCENT:
    case PET_STARRY:
    case PET_SURPRISED:
      petTargetOpenL = 1.15f;
      petTargetOpenR = 1.15f;
      break;
    case PET_BLUSH:
      petTargetX = 4.0f;
      petTargetY = 1.0f;
      petTargetOpenL = 0.90f;
      petTargetOpenR = 0.90f;
      break;
    case PET_SIDE_EYE:
      petTargetX = -8.0f;
      petTargetOpenL = 0.70f;
      petTargetOpenR = 0.70f;
      break;
    case PET_SAD_POUT:
    case PET_SLEEPY_YAWN:
      petTargetY = 3.0f;
      petTargetOpenL = 0.15f;
      petTargetOpenR = 0.15f;
      break;
    case PET_CRYING:
      petTargetY = 2.0f;
      petTargetOpenL = 0.20f;
      petTargetOpenR = 0.20f;
      break;
    default:
      break;
  }
}

void setPetReaction(PetReaction r, unsigned long now) {
  petReaction     = r;
  petReactStartMs = now;
  petSettledIdle  = false;
  petBlinkState   = BLINK_NONE;
  petBlinkFactor  = 1.0f;
  petNextBlinkMs  = now + 2600;
  configurePetTargets(r);
}

void openPetMode(unsigned long now) {
  petCuteIdx  = 1;
  petDramaIdx = 9;
  petCurX     = 0.0f;
  petCurY     = 0.0f;
  petCurOpenL = 0.2f;
  petCurOpenR = 0.2f;
  setPetReaction(PET_CUTE_SMILE, now);
}

void handleTouchInPetMode(TouchEvent evt, unsigned long now) {
  if (evt == TOUCH_LEFT_SHORT) {
    setPetReaction((PetReaction)petCuteIdx, now);
    petCuteIdx = (petCuteIdx + 1) % 9;
  } else if (evt == TOUCH_RIGHT_SHORT) {
    setPetReaction((PetReaction)petDramaIdx, now);
    petDramaIdx++;
    if (petDramaIdx >= PET_COUNT) petDramaIdx = 9;
  } else if (evt == TOUCH_SELECT) {
    // Long touch on either sensor: Kiss Heart love reaction!
    setPetReaction(PET_KISS_HEART, now);
  }
}

void updatePetMode(unsigned long now) {
  if (!petSettledIdle && (now - petReactStartMs >= 5000)) {
    petSettledIdle = true;
    petTargetX = 0.0f;
    petTargetY = 0.0f;
    petTargetOpenL = 1.0f;
    petTargetOpenR = 1.0f;
  }

  // Smooth exponential easing every frame
  float speed = 0.24f;
  petCurX     = smoothApproach(petCurX, petTargetX, speed);
  petCurY     = smoothApproach(petCurY, petTargetY, speed);
  petCurOpenL = smoothApproach(petCurOpenL, petTargetOpenL, speed);
  petCurOpenR = smoothApproach(petCurOpenR, petTargetOpenR, speed);

  // Gentle natural blinking for open-eye states
  if (petBlinkState == BLINK_NONE) {
    if (now >= petNextBlinkMs) {
      petBlinkState = BLINK_CLOSING;
    }
  } else if (petBlinkState == BLINK_CLOSING) {
    petBlinkFactor -= 0.25f;
    if (petBlinkFactor <= 0.08f) {
      petBlinkFactor = 0.08f;
      petBlinkState = BLINK_OPENING;
    }
  } else if (petBlinkState == BLINK_OPENING) {
    petBlinkFactor += 0.25f;
    if (petBlinkFactor >= 1.0f) {
      petBlinkFactor = 1.0f;
      petBlinkState = BLINK_NONE;
      petNextBlinkMs = now + random(2600, 4800);
    }
  }
}

// =========================================================
// CRISP PIXEL EMOJI ART HELPERS
// =========================================================

// Smooth curved eyelid: curveUp=true -> happy arch, curveUp=false -> peaceful closed lid
void drawCurvedEyelid(int cx, int cy, bool curveUp) {
  const int r = 12;
  if (curveUp) {
    display.fillCircle(cx, cy + 7, r, SSD1306_WHITE);
    display.fillCircle(cx, cy + 10, r, SSD1306_BLACK);
    display.fillRect(cx - 14, cy + 5, 28, 18, SSD1306_BLACK);
  } else {
    display.fillCircle(cx, cy - 7, r, SSD1306_WHITE);
    display.fillCircle(cx, cy - 10, r, SSD1306_BLACK);
    display.fillRect(cx - 14, cy - 22, 28, 17, SSD1306_BLACK);
  }
}

// Crisp symmetric 15x13 pixel heart centered at (cx, cy)
void drawBigHeart(int cx, int cy) {
  display.drawFastHLine(cx - 5, cy - 5, 4, SSD1306_WHITE);
  display.drawFastHLine(cx + 2, cy - 5, 4, SSD1306_WHITE);
  display.drawFastHLine(cx - 6, cy - 4, 6, SSD1306_WHITE);
  display.drawFastHLine(cx + 1, cy - 4, 6, SSD1306_WHITE);
  display.drawFastHLine(cx - 7, cy - 3, 15, SSD1306_WHITE);
  display.drawFastHLine(cx - 7, cy - 2, 15, SSD1306_WHITE);
  display.drawFastHLine(cx - 6, cy - 1, 13, SSD1306_WHITE);
  display.drawFastHLine(cx - 5, cy,     11, SSD1306_WHITE);
  display.drawFastHLine(cx - 4, cy + 1, 9,  SSD1306_WHITE);
  display.drawFastHLine(cx - 3, cy + 2, 7,  SSD1306_WHITE);
  display.drawFastHLine(cx - 2, cy + 3, 5,  SSD1306_WHITE);
  display.drawFastHLine(cx - 1, cy + 4, 3,  SSD1306_WHITE);
  display.drawPixel(cx, cy + 5, SSD1306_WHITE);
}

// Crisp symmetric 9x8 mini heart centered at (cx, cy)
void drawMiniHeart(int cx, int cy) {
  display.drawFastHLine(cx - 3, cy - 3, 3, SSD1306_WHITE);
  display.drawFastHLine(cx + 1, cy - 3, 3, SSD1306_WHITE);
  display.drawFastHLine(cx - 4, cy - 2, 9, SSD1306_WHITE);
  display.drawFastHLine(cx - 4, cy - 1, 9, SSD1306_WHITE);
  display.drawFastHLine(cx - 3, cy,     7, SSD1306_WHITE);
  display.drawFastHLine(cx - 2, cy + 1, 5, SSD1306_WHITE);
  display.drawFastHLine(cx - 1, cy + 2, 3, SSD1306_WHITE);
  display.drawPixel(cx, cy + 3, SSD1306_WHITE);
}

void drawStarEye(int cx, int cy, int r) {
  display.fillTriangle(cx, cy - r, cx - 3, cy + 2, cx + 3, cy + 2, SSD1306_WHITE);
  display.fillTriangle(cx, cy + r, cx - 3, cy - 2, cx + 3, cy - 2, SSD1306_WHITE);
  display.fillTriangle(cx - r, cy, cx + 2, cy - 3, cx + 2, cy + 3, SSD1306_WHITE);
  display.fillTriangle(cx + r, cy, cx - 2, cy - 3, cx - 2, cy + 3, SSD1306_WHITE);
}

void drawSmileMouth(int cx, int cy) {
  display.fillCircle(cx, cy - 2, 6, SSD1306_WHITE);
  display.fillCircle(cx, cy - 4, 5, SSD1306_BLACK);
  display.fillRect(cx - 7, cy - 9, 14, 7, SSD1306_BLACK);
}

void drawFrownMouth(int cx, int cy) {
  display.fillCircle(cx, cy + 4, 6, SSD1306_WHITE);
  display.fillCircle(cx, cy + 6, 5, SSD1306_BLACK);
  display.fillRect(cx - 7, cy + 4, 14, 7, SSD1306_BLACK);
}

void drawKissMouth(int cx, int cy) {
  // Crisp pixel '3' kiss pucker
  display.drawPixel(cx - 1, cy - 3, SSD1306_WHITE);
  display.drawPixel(cx,     cy - 3, SSD1306_WHITE);
  display.drawPixel(cx + 1, cy - 2, SSD1306_WHITE);
  display.drawPixel(cx,     cy - 1, SSD1306_WHITE);
  display.drawPixel(cx - 1, cy - 1, SSD1306_WHITE);
  display.drawPixel(cx + 1, cy,     SSD1306_WHITE);
  display.drawPixel(cx,     cy + 1, SSD1306_WHITE);
  display.drawPixel(cx - 1, cy + 1, SSD1306_WHITE);
}

void drawBlushCheeks(int lx, int rx, int y) {
  for (int i = -1; i <= 1; i++) {
    int bxL = lx + (i * 4);
    int bxR = rx + (i * 4);
    display.drawLine(bxL - 1, y + 2, bxL + 1, y, SSD1306_WHITE);
    display.drawLine(bxR - 1, y + 2, bxR + 1, y, SSD1306_WHITE);
  }
}

void drawAngerMark(int x, int y) {
  display.drawLine(x - 4, y - 1, x - 1, y - 1, SSD1306_WHITE);
  display.drawLine(x - 1, y - 1, x - 1, y - 4, SSD1306_WHITE);
  display.drawLine(x + 1, y - 4, x + 1, y - 1, SSD1306_WHITE);
  display.drawLine(x + 1, y - 1, x + 4, y - 1, SSD1306_WHITE);
  display.drawLine(x - 4, y + 1, x - 1, y + 1, SSD1306_WHITE);
  display.drawLine(x - 1, y + 1, x - 1, y + 4, SSD1306_WHITE);
  display.drawLine(x + 1, y + 4, x + 1, y + 1, SSD1306_WHITE);
  display.drawLine(x + 1, y + 1, x + 4, y + 1, SSD1306_WHITE);
}

void drawPetSparkle(int x, int y, int s) {
  display.drawLine(x - s, y, x + s, y, SSD1306_WHITE);
  display.drawLine(x, y - s, x, y + s, SSD1306_WHITE);
}

void drawMusicNote(int x, int y) {
  display.fillCircle(x, y, 2, SSD1306_WHITE);
  display.drawLine(x + 2, y, x + 2, y - 8, SSD1306_WHITE);
  display.drawLine(x + 2, y - 8, x + 6, y - 6, SSD1306_WHITE);
}

void drawSweatDrop(int x, int y) {
  display.fillTriangle(x, y - 5, x - 3, y, x + 3, y, SSD1306_WHITE);
  display.fillCircle(x, y + 1, 3, SSD1306_WHITE);
}

void drawSquintBracket(int cx, int cy, bool leftPointingRight) {
  if (leftPointingRight) {
    // '>' eye
    display.drawLine(cx - 7, cy - 6, cx + 5, cy, SSD1306_WHITE);
    display.drawLine(cx - 7, cy - 5, cx + 5, cy + 1, SSD1306_WHITE);
    display.drawLine(cx - 7, cy + 6, cx + 5, cy, SSD1306_WHITE);
    display.drawLine(cx - 7, cy + 5, cx + 5, cy - 1, SSD1306_WHITE);
  } else {
    // '<' eye
    display.drawLine(cx + 7, cy - 6, cx - 5, cy, SSD1306_WHITE);
    display.drawLine(cx + 7, cy - 5, cx - 5, cy + 1, SSD1306_WHITE);
    display.drawLine(cx + 7, cy + 6, cx - 5, cy, SSD1306_WHITE);
    display.drawLine(cx + 7, cy + 5, cx - 5, cy - 1, SSD1306_WHITE);
  }
}

void drawPetMode(unsigned long now) {
  int lx = EYE_CENTER_X - EYE_SPACING_HALF + (int)round(petCurX);
  int rx = EYE_CENTER_X + EYE_SPACING_HALF + (int)round(petCurX);
  int cy = 25 + (int)round(petCurY);

  // Smoothly settled idle between taps
  if (petSettledIdle) {
    int idleX = (int)round(sinf(now * 0.0014f) * 5.0f);
    float openL = petCurOpenL * petBlinkFactor;
    float openR = petCurOpenR * petBlinkFactor;
    if (openL <= 0.20f) {
      drawCurvedEyelid(lx + idleX, cy, false);
      drawCurvedEyelid(rx + idleX, cy, false);
    } else {
      drawSingleEye(lx + idleX, cy, currentStyle, EXPR_NORMAL, openL, true);
      drawSingleEye(rx + idleX, cy, currentStyle, EXPR_NORMAL, openR, false);
    }
    drawBlushCheeks(lx + idleX, rx + idleX, cy + 17);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    drawCenteredText("L:Cute  R:Mood", 55, 1);
    return;
  }

  float smoothBob = sinf(now * 0.008f) * 2.0f;
  int by = cy + (int)round(smoothBob);

  switch (petReaction) {
    case PET_CUTE_SMILE:
      if (petCurOpenL > 0.35f) {
        drawSingleEye(lx, by, currentStyle, EXPR_NORMAL, petCurOpenL, true);
        drawSingleEye(rx, by, currentStyle, EXPR_NORMAL, petCurOpenR, false);
      } else {
        drawCurvedEyelid(lx, by, true);
        drawCurvedEyelid(rx, by, true);
      }
      drawBlushCheeks(lx, rx, by + 13);
      drawSmileMouth(64, by + 17);
      break;

    case PET_INNOCENT: {
      float oL = petCurOpenL * petBlinkFactor;
      float oR = petCurOpenR * petBlinkFactor;
      int iy = cy - 1 + (int)round(sinf(now * 0.004f) * 1.2f);
      drawSingleEye(lx, iy, STYLE_ROUND, EXPR_NORMAL, oL, true);
      drawSingleEye(rx, iy, STYLE_ROUND, EXPR_NORMAL, oR, false);
      // Glossy puppy-eye highlights
      if (oL > 0.5f) {
        display.fillCircle(lx - 4, iy - 4, 3, SSD1306_BLACK);
        display.fillCircle(lx + 4, iy + 4, 1, SSD1306_BLACK);
        display.fillCircle(rx - 4, iy - 4, 3, SSD1306_BLACK);
        display.fillCircle(rx + 4, iy + 4, 1, SSD1306_BLACK);
      }
      drawBlushCheeks(lx, rx, iy + 17);
      drawFrownMouth(64, iy + 17);
      break;
    }

    case PET_HEART_EYES: {
      int hy = cy - 1 + (int)round(sinf(now * 0.007f) * 2.5f);
      drawBigHeart(lx, hy);
      drawBigHeart(rx, hy);
      drawSmileMouth(64, hy + 17);
      break;
    }

    case PET_KISS_HEART: {
      // Classic Kiss Heart emoji: happy arch left, winking right, kiss lips, drifting heart
      drawCurvedEyelid(lx, by, true);
      if (petCurOpenR > 0.35f) {
        drawSingleEye(rx, by, currentStyle, EXPR_NORMAL, petCurOpenR, false);
      } else {
        drawCurvedEyelid(rx, by, false);
      }
      drawBlushCheeks(lx, rx, by + 12);
      drawKissMouth(64, by + 16);

      // Smooth sine-drifting mini heart rising from the kiss lips through center gap
      float t = (float)(now % 1600) / 1600.0f;
      int hx = 64 + (int)round(sinf(t * 6.283f) * 3.0f);
      int hy = (by + 11) - (int)round(t * 26.0f);
      drawMiniHeart(hx, hy);
      break;
    }

    case PET_BLUSH: {
      float oL = petCurOpenL * petBlinkFactor;
      float oR = petCurOpenR * petBlinkFactor;
      drawSingleEye(lx, cy, currentStyle, EXPR_NORMAL, oL, true);
      drawSingleEye(rx, cy, currentStyle, EXPR_NORMAL, oR, false);
      drawBlushCheeks(lx, rx, cy + 16);
      drawSmileMouth(64, cy + 18);
      break;
    }

    case PET_WINK: {
      float oL = petCurOpenL * petBlinkFactor;
      drawSingleEye(lx, cy, currentStyle, EXPR_NORMAL, oL, true);
      if (petCurOpenR > 0.35f) {
        drawSingleEye(rx, cy, currentStyle, EXPR_NORMAL, petCurOpenR, false);
      } else {
        drawCurvedEyelid(rx, cy, true);
      }
      drawSmileMouth(64, cy + 17);
      drawPetSparkle(108, 13 + (int)round(sinf(now * 0.008f) * 2.0f), 3);
      break;
    }

    case PET_STARRY: {
      int sy = cy - 1 + (int)round(sinf(now * 0.009f) * 2.5f);
      drawStarEye(lx, sy, 10);
      drawStarEye(rx, sy, 10);
      drawSmileMouth(64, sy + 17);
      int sp = 2 + (int)round((sinf(now * 0.01f) + 1.0f));
      drawPetSparkle(11, 14, sp);
      drawPetSparkle(116, 14, 5 - sp);
      break;
    }

    case PET_SINGING:
      drawCurvedEyelid(lx, by, true);
      drawCurvedEyelid(rx, by, true);
      drawSmileMouth(64, by + 16);
      drawMusicNote(111, 22 + (int)round(sinf(now * 0.009f) * 4.0f));
      drawMusicNote(12,  24 - (int)round(sinf(now * 0.009f) * 3.0f));
      break;

    case PET_COZY: {
      int cySoft = cy + (int)round(sinf(now * 0.004f) * 1.5f);
      drawCurvedEyelid(lx, cySoft, false);
      drawCurvedEyelid(rx, cySoft, false);
      drawBlushCheeks(lx, rx, cySoft + 12);
      drawSmileMouth(64, cySoft + 16);
      int hy = 15 + (int)round(sinf(now * 0.005f) * 3.0f);
      drawMiniHeart(112, hy);
      break;
    }

    case PET_SURPRISED: {
      float oL = petCurOpenL * petBlinkFactor;
      float oR = petCurOpenR * petBlinkFactor;
      drawSingleEye(lx, cy - 2, STYLE_ROUND, EXPR_NORMAL, oL, true);
      drawSingleEye(rx, cy - 2, STYLE_ROUND, EXPR_NORMAL, oR, false);
      display.drawCircle(64, 44, 4, SSD1306_WHITE);
      display.setTextSize(2);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(113, 12);
      display.print("!");
      break;
    }

    case PET_SIDE_EYE: {
      float oL = petCurOpenL * petBlinkFactor;
      float oR = petCurOpenR * petBlinkFactor;
      drawSingleEye(lx, cy, STYLE_WIDE, EXPR_FOCUS, oL, true);
      drawSingleEye(rx, cy, STYLE_WIDE, EXPR_FOCUS, oR, false);
      display.drawFastHLine(56, 44, 16, SSD1306_WHITE);
      break;
    }

    case PET_NERVOUS: {
      float oL = petCurOpenL * petBlinkFactor;
      float oR = petCurOpenR * petBlinkFactor;
      drawSingleEye(lx, cy, currentStyle, EXPR_SAD, oL, true);
      drawSingleEye(rx, cy, currentStyle, EXPR_SAD, oR, false);
      drawFrownMouth(64, cy + 19);
      float dt = (float)(now % 1400) / 1400.0f;
      drawSweatDrop(114, 14 + (int)round(dt * 12.0f));
      break;
    }

    case PET_GRUMPY: {
      float oL = petCurOpenL * petBlinkFactor;
      float oR = petCurOpenR * petBlinkFactor;
      drawSingleEye(lx, cy, currentStyle, EXPR_ANGRY, oL, true);
      drawSingleEye(rx, cy, currentStyle, EXPR_ANGRY, oR, false);
      drawFrownMouth(64, cy + 19);
      drawAngerMark(112, 13);
      break;
    }

    case PET_FURIOUS: {
      int shakeX = (int)round(sinf(now * 0.06f) * 2.5f);
      drawSingleEye(lx + shakeX, cy, currentStyle, EXPR_ANGRY, 1.0f, true);
      drawSingleEye(rx + shakeX, cy, currentStyle, EXPR_ANGRY, 1.0f, false);
      drawFrownMouth(64 + shakeX, cy + 19);
      drawAngerMark(112, 12);
      drawAngerMark(14, 14);
      break;
    }

    case PET_SAD_POUT:
      drawCurvedEyelid(lx, cy + 2, false);
      drawCurvedEyelid(rx, cy + 2, false);
      drawFrownMouth(64, cy + 18);
      break;

    case PET_CRYING: {
      int cryY = cy + (int)round(sinf(now * 0.015f) * 1.0f);
      if (petCurOpenL > 0.35f) {
        drawSingleEye(lx, cryY, currentStyle, EXPR_SAD, petCurOpenL, true);
        drawSingleEye(rx, cryY, currentStyle, EXPR_SAD, petCurOpenR, false);
      } else {
        drawSquintBracket(lx, cryY, true);
        drawSquintBracket(rx, cryY, false);
      }
      drawFrownMouth(64, cryY + 17);

      // Continuous smooth falling tear streams
      float t1 = (float)(now % 900) / 900.0f;
      float t2 = (float)((now + 450) % 900) / 900.0f;
      int y1 = cryY + 6 + (int)round(t1 * 18.0f);
      int y2 = cryY + 6 + (int)round(t2 * 18.0f);
      display.fillRect(lx - 4, min(51, y1), 3, 4, SSD1306_WHITE);
      display.fillRect(lx + 1, min(51, y2), 3, 4, SSD1306_WHITE);
      display.fillRect(rx - 4, min(51, y2), 3, 4, SSD1306_WHITE);
      display.fillRect(rx + 1, min(51, y1), 3, 4, SSD1306_WHITE);
      break;
    }

    case PET_DIZZY: {
      int dyL = cy + (int)round(sinf(now * 0.009f) * 3.5f);
      int dyR = cy - (int)round(sinf(now * 0.009f) * 3.5f);
      drawSingleEye(lx, dyL, STYLE_ROUND, EXPR_NORMAL, 1.0f, true);
      drawSingleEye(rx, dyR, STYLE_ROUND, EXPR_NORMAL, 0.7f, false);
      int sx = 64 + (int)round(sinf(now * 0.008f) * 14.0f);
      drawPetSparkle(sx, 7, 2);
      display.drawCircle(64, 44, 3, SSD1306_WHITE);
      break;
    }

    case PET_SLEEPY_YAWN: {
      drawCurvedEyelid(lx, cy + 2, false);
      drawCurvedEyelid(rx, cy + 2, false);
      display.fillCircle(64, 43, 3, SSD1306_WHITE);
      float zt = (float)(now % 1600) / 1600.0f;
      int zy = 20 - (int)round(zt * 12.0f);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(108, zy);
      display.print("z");
      display.setCursor(116, max(2, zy - 6));
      display.print("Z");
      break;
    }

    default:
      break;
  }

  // Show reaction name briefly at the bottom
  if ((now - petReactStartMs) < 2200) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    drawCenteredText(PET_NAMES[petReaction], 55, 1);
  }
}

#endif
