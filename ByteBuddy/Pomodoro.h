#ifndef POMODORO_H
#define POMODORO_H

#include "Display.h"
#include "TouchControl.h"
#include "Expressions.h"

enum PomoMode {
  POMO_STUDY = 0,
  POMO_BREAK
};

// Configurable durations (adjustable in Settings later)
int pomoStudyMinutes = 25;
int pomoBreakMinutes = 5;

// Runtime timer state
PomoMode pomoMode             = POMO_STUDY;
bool pomoRunning              = false;
bool pomoHasStarted           = false;
bool pomoCelebrating          = false;
bool pomoCelebratedStudy      = true;
unsigned long pomoRemainingMs = 25UL * 60000UL;
unsigned long pomoTotalMs     = 25UL * 60000UL;
unsigned long lastPomoTickMs  = 0;
unsigned long pomoCelebrateMs = 0;

// 0 = Start/Pause/Resume, 1 = Reset, 2 = Mode
int pomoCursor = 0;

unsigned long getConfiguredDurationMs(PomoMode mode) {
  int mins = (mode == POMO_STUDY) ? pomoStudyMinutes : pomoBreakMinutes;
  return (unsigned long)mins * 60000UL;
}

void resetPomodoroTimer() {
  pomoRunning    = false;
  pomoHasStarted = false;
  pomoTotalMs    = getConfiguredDurationMs(pomoMode);
  pomoRemainingMs = pomoTotalMs;
}

void syncPomodoroDurations() {
  // Apply new settings immediately if timer is idle (not actively mid-session)
  if (!pomoRunning && !pomoHasStarted) {
    resetPomodoroTimer();
  }
}

void openPomodoro() {
  pomoCelebrating = false;
  pomoCursor = 0;
  if (!pomoRunning && !pomoHasStarted) {
    resetPomodoroTimer();
  }
}

void finishCelebration() {
  pomoCelebrating = false;
  pomoMode = pomoCelebratedStudy ? POMO_BREAK : POMO_STUDY;
  resetPomodoroTimer();
  pomoCursor = 0;
}

// Returns true if Pomodoro just finished and needs attention
bool updatePomodoro(unsigned long now) {
  if (pomoCelebrating) {
    if (now - pomoCelebrateMs >= 4500) {
      finishCelebration();
    }
    return false;
  }

  if (!pomoRunning) return false;

  unsigned long dt = now - lastPomoTickMs;
  lastPomoTickMs = now;

  if (dt >= pomoRemainingMs) {
    pomoRemainingMs     = 0;
    pomoRunning         = false;
    pomoHasStarted      = false;
    pomoCelebrating     = true;
    pomoCelebratedStudy = (pomoMode == POMO_STUDY);
    pomoCelebrateMs     = now;
    return true;
  }

  pomoRemainingMs -= dt;
  return false;
}

void handleTouchInPomodoro(TouchEvent evt, unsigned long now) {
  if (pomoCelebrating) {
    if (evt == TOUCH_SELECT) {
      finishCelebration();
    }
    return;
  }

  if (evt == TOUCH_LEFT_SHORT) {
    pomoCursor = (pomoCursor + 2) % 3;  // Move left across 3 buttons
  } else if (evt == TOUCH_RIGHT_SHORT) {
    pomoCursor = (pomoCursor + 1) % 3;  // Move right across 3 buttons
  } else if (evt == TOUCH_SELECT) {
    if (pomoCursor == 0) {
      // Start / Pause / Resume
      if (pomoRunning) {
        pomoRunning = false;
      } else {
        pomoRunning    = true;
        pomoHasStarted = true;
        lastPomoTickMs = now;
      }
    } else if (pomoCursor == 1) {
      // Reset
      resetPomodoroTimer();
    } else if (pomoCursor == 2) {
      // Switch Study <-> Break
      pomoMode = (pomoMode == POMO_STUDY) ? POMO_BREAK : POMO_STUDY;
      resetPomodoroTimer();
    }
  }
}

void drawSparkle(int x, int y, int size) {
  display.drawLine(x - size, y, x + size, y, SSD1306_WHITE);
  display.drawLine(x, y - size, x, y + size, SSD1306_WHITE);
}

void drawPomodoroCelebration(unsigned long now) {
  float bounceY = sinf(now * 0.015f) * 3.5f;
  int eyeY = 25 + (int)round(bounceY);

  drawSingleEye(EYE_CENTER_X - EYE_SPACING_HALF, eyeY, currentStyle, EXPR_HAPPY, 1.0f, true);
  drawSingleEye(EYE_CENTER_X + EYE_SPACING_HALF, eyeY, currentStyle, EXPR_HAPPY, 1.0f, false);

  // Twinkling celebration sparkles
  bool phase = ((now / 200) % 2) == 0;
  drawSparkle(12, 14, phase ? 3 : 2);
  drawSparkle(115, 14, phase ? 2 : 3);
  drawSparkle(18, 38, phase ? 2 : 3);
  drawSparkle(109, 38, phase ? 3 : 2);

  display.setTextColor(SSD1306_WHITE);
  drawCenteredText(pomoCelebratedStudy ? "STUDY COMPLETE!" : "BREAK COMPLETE!", 52, 1);
}

void drawPomoButton(int x, int y, int w, const char* label, bool selected) {
  if (selected) {
    display.fillRoundRect(x, y, w, 12, 2, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.drawRoundRect(x, y, w, 12, 2, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }
  int16_t x1, y1;
  uint16_t tw, th;
  display.setTextSize(1);
  display.getTextBounds(label, 0, y, &x1, &y1, &tw, &th);
  display.setCursor(x + (w - (int)tw) / 2, y + 2);
  display.print(label);
}

void drawPomodoroScreen(unsigned long now) {
  if (pomoCelebrating) {
    drawPomodoroCelebration(now);
    return;
  }

  // 1. Top-left mode & status text
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2);
  display.print(pomoMode == POMO_STUDY ? "STUDY" : "BREAK");

  display.setCursor(2, 12);
  if (pomoRunning) {
    display.print("RUNNING");
  } else if (pomoHasStarted) {
    display.print("PAUSED");
  } else {
    display.print("READY");
  }

  // 2. Top-right mini Desk Buddy eyes (Focus while studying, Happy on break)
  Expression miniExpr = EXPR_NORMAL;
  if (pomoRunning) {
    miniExpr = (pomoMode == POMO_STUDY) ? EXPR_FOCUS : EXPR_HAPPY;
  }
  drawMiniEyes(104, 11, miniExpr, now);

  // 3. Large MM:SS remaining time
  unsigned long totalSecs = (pomoRemainingMs + 999) / 1000;
  if (pomoRemainingMs == 0) totalSecs = 0;
  int mins = totalSecs / 60;
  int secs = totalSecs % 60;

  char timeBuf[8];
  snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", mins, secs);
  display.setTextColor(SSD1306_WHITE);
  drawCenteredText(timeBuf, 23, 2);

  // 4. Progress bar
  display.drawRect(8, 43, 112, 5, SSD1306_WHITE);
  if (pomoTotalMs > 0) {
    float done = 1.0f - ((float)pomoRemainingMs / (float)pomoTotalMs);
    int fillW = (int)(108 * constrain(done, 0.0f, 1.0f));
    if (fillW > 0) {
      display.fillRect(10, 45, fillW, 1, SSD1306_WHITE);
    }
  }

  // 5. Action buttons at bottom
  const char* primaryLabel = pomoRunning ? "Pause" : (pomoHasStarted ? "Resume" : "Start");
  drawPomoButton(2,  51, 44, primaryLabel, pomoCursor == 0);
  drawPomoButton(49, 51, 38, "Reset",      pomoCursor == 1);
  drawPomoButton(90, 51, 36, "Mode",       pomoCursor == 2);
}

#endif
