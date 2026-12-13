#ifndef TOUCH_CONTROL_H
#define TOUCH_CONTROL_H

#include <Arduino.h>

#define TOUCH_LEFT_PIN 18
#define TOUCH_RIGHT_PIN 19

// Change to LOW if your TTP223 modules are active-low
#define TOUCH_ACTIVE_LEVEL HIGH

enum TouchEvent {
  TOUCH_NONE = 0,
  TOUCH_LEFT_SHORT,   // Navigate Up / Left
  TOUCH_RIGHT_SHORT,  // Navigate Down / Right
  TOUCH_SELECT,       // Left OR Right Long Touch
  TOUCH_HOME_MENU     // Both held together for ~5 seconds
};

struct TouchButton {
  uint8_t pin;
  bool rawLast;
  unsigned long lastChangeMs;
  bool stablePressed;
  bool prevStablePressed;
  unsigned long pressStartMs;
  bool actionConsumed;
};

const unsigned long TOUCH_PRESS_NORMAL_MS     = 40;
const unsigned long TOUCH_PRESS_GAME_MS       = 70;
const unsigned long TOUCH_RELEASE_DEBOUNCE_MS = 30;
const unsigned long TOUCH_LONG_PRESS_MS       = 650;
const unsigned long TOUCH_MENU_HOLD_MS        = 3000;
const unsigned long TOUCH_PROGRESS_SHOW_MS    = 350;

unsigned long activePressDebounceMs = TOUCH_PRESS_NORMAL_MS;

void setTouchGameMode(bool inGame) {
  activePressDebounceMs = inGame ? TOUCH_PRESS_GAME_MS : TOUCH_PRESS_NORMAL_MS;
}

TouchButton leftBtn  = {TOUCH_LEFT_PIN,  false, 0, false, false, 0, false};
TouchButton rightBtn = {TOUCH_RIGHT_PIN, false, 0, false, false, 0, false};

bool bothHoldActive  = false;
bool bothHoldFired   = false;
bool waitBothRelease = false;
unsigned long bothStartMs = 0;

void initTouch() {
  pinMode(TOUCH_LEFT_PIN, INPUT);
  pinMode(TOUCH_RIGHT_PIN, INPUT);
}

void updateButtonDebounce(TouchButton &btn, unsigned long now) {
  bool rawPressed = (digitalRead(btn.pin) == TOUCH_ACTIVE_LEVEL);

  if (rawPressed != btn.rawLast) {
    btn.rawLast = rawPressed;
    btn.lastChangeMs = now;
  }

  btn.prevStablePressed = btn.stablePressed;

  unsigned long requiredMs = rawPressed ? activePressDebounceMs : TOUCH_RELEASE_DEBOUNCE_MS;
  if ((now - btn.lastChangeMs) >= requiredMs) {
    if (rawPressed != btn.stablePressed) {
      btn.stablePressed = rawPressed;
      if (btn.stablePressed) {
        btn.pressStartMs = now;
        btn.actionConsumed = false;
      }
    }
  }
}

TouchEvent pollTouchEvents(unsigned long now) {
  updateButtonDebounce(leftBtn, now);
  updateButtonDebounce(rightBtn, now);

  bool leftJustReleased  = (!leftBtn.stablePressed  && leftBtn.prevStablePressed);
  bool rightJustReleased = (!rightBtn.stablePressed && rightBtn.prevStablePressed);

  // 1. Both sensors held together -> Main Menu shortcut after ~5 seconds
  if (leftBtn.stablePressed && rightBtn.stablePressed) {
    leftBtn.actionConsumed = true;
    rightBtn.actionConsumed = true;
    waitBothRelease = true;

    if (!bothHoldActive) {
      bothHoldActive = true;
      bothHoldFired = false;
      bothStartMs = now;
    } else if (!bothHoldFired && (now - bothStartMs >= TOUCH_MENU_HOLD_MS)) {
      bothHoldFired = true;
      return TOUCH_HOME_MENU;
    }
    return TOUCH_NONE;
  }

  bothHoldActive = false;
  bothHoldFired = false;

  // Prevent stray short-presses while lifting fingers after a dual hold
  if (waitBothRelease) {
    if (!leftBtn.stablePressed && !rightBtn.stablePressed) {
      waitBothRelease = false;
    }
    return TOUCH_NONE;
  }

  // 2. Left sensor: long touch -> SELECT, short release -> LEFT_SHORT
  if (leftBtn.stablePressed && !leftBtn.actionConsumed) {
    if ((now - leftBtn.pressStartMs) >= TOUCH_LONG_PRESS_MS) {
      leftBtn.actionConsumed = true;
      return TOUCH_SELECT;
    }
  }
  if (leftJustReleased && !leftBtn.actionConsumed) {
    return TOUCH_LEFT_SHORT;
  }

  // 3. Right sensor: long touch -> SELECT, short release -> RIGHT_SHORT
  if (rightBtn.stablePressed && !rightBtn.actionConsumed) {
    if ((now - rightBtn.pressStartMs) >= TOUCH_LONG_PRESS_MS) {
      rightBtn.actionConsumed = true;
      return TOUCH_SELECT;
    }
  }
  if (rightJustReleased && !rightBtn.actionConsumed) {
    return TOUCH_RIGHT_SHORT;
  }

  return TOUCH_NONE;
}

float getDualHoldProgress(unsigned long now) {
  if (!bothHoldActive) return 0.0f;
  unsigned long held = now - bothStartMs;
  if (held < TOUCH_PROGRESS_SHOW_MS) return 0.0f;
  return constrain((float)held / (float)TOUCH_MENU_HOLD_MS, 0.0f, 1.0f);
}

// Live debounced states for real-time mini-games
bool isLeftHeld()         { return leftBtn.stablePressed; }
bool isRightHeld()        { return rightBtn.stablePressed; }
bool isLeftJustPressed()  { return leftBtn.stablePressed && !leftBtn.prevStablePressed; }
bool isRightJustPressed() { return rightBtn.stablePressed && !rightBtn.prevStablePressed; }

#endif
