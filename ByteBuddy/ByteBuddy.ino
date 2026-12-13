/*
  ByteBuddy V1 - Interactive Desktop Companion (Final)
  Hardware: ESP32 (30-pin), 128x64 I2C OLED (21/22), 2x TTP223 (18/19)
*/

#include "Display.h"
#include "TouchControl.h"
#include "Expressions.h"
#include "Pomodoro.h"
#include "Games.h"
#include "PetMode.h"

enum AppState {
  APP_EYES_IDLE = 0,
  APP_MAIN_MENU,
  APP_PET_MODE,
  APP_POMODORO,
  APP_GAMES_MENU,
  APP_GAME_PLAY,
  APP_SETTINGS,
  APP_SLEEP
};

const int MAIN_MENU_COUNT = 6;
const char* MAIN_MENU_ITEMS[MAIN_MENU_COUNT] = {
  "Eyes (Home)",
  "Pet Mode",
  "Pomodoro",
  "Mini-Games",
  "Settings",
  "Sleep"
};

const int SETTINGS_COUNT = 8;
const char* SETTINGS_LABELS[SETTINGS_COUNT] = {
  "Eye Style",
  "Expression",
  "Brightness",
  "Anim Speed",
  "Study Min",
  "Break Min",
  "Sleep Now",
  "< Back"
};

const uint8_t BRIGHTNESS_VALUES[5] = {20, 75, 135, 195, 255};
const char* BRIGHTNESS_NAMES[5]    = {"20%", "40%", "60%", "80%", "100%"};

const float ANIM_SPEED_VALUES[3]   = {0.12f, 0.22f, 0.36f};
const char* ANIM_SPEED_NAMES[3]    = {"Slow", "Normal", "Fast"};

AppState appState = APP_EYES_IDLE;
int mainMenuIndex = 0;
int mainMenuScroll = 0;

int settingsIndex    = 0;
int settingsScroll   = 0;
bool settingsEditing = false;
int brightnessIdx    = 3;  // Default 80% (contrast 195)
int animSpeedIdx     = 1;  // Default Normal (0.22)

int idleTapCount = 0;
unsigned long lastIdleTapMs = 0;
const unsigned long MULTI_TAP_WINDOW_MS = 900;

const unsigned long FRAME_INTERVAL_MS = 25;  // ~40 FPS
unsigned long lastFrameMs = 0;

void updateListScroll(int index, int &scroll, int totalCount) {
  if (index < scroll) {
    scroll = index;
  } else if (index >= scroll + 4) {
    scroll = index - 3;
  }
  if (scroll < 0) scroll = 0;
  if (totalCount > 4 && scroll > totalCount - 4) scroll = totalCount - 4;
}

void openSettings() {
  settingsIndex   = 0;
  settingsScroll  = 0;
  settingsEditing = false;
}

void stepSettingValue(int index, int delta) {
  switch (index) {
    case 0:  // Eye Style
      currentStyle = (EyeStyle)((currentStyle + delta + STYLE_COUNT) % STYLE_COUNT);
      break;
    case 1: {  // Expression (0..5 = Normal..Sleepy, 6 = Mixed)
      int totalModes = EXPR_COUNT + 1;
      int curMode = mixedExprMode ? EXPR_COUNT : (int)preferredExpr;
      curMode = (curMode + delta + totalModes) % totalModes;
      if (curMode == EXPR_COUNT) {
        mixedExprMode = true;
        nextMixedExprMs = 0;
      } else {
        mixedExprMode = false;
        preferredExpr = (Expression)curMode;
      }
      break;
    }
    case 2:  // OLED Brightness
      brightnessIdx = constrain(brightnessIdx + delta, 0, 4);
      setOledBrightness(BRIGHTNESS_VALUES[brightnessIdx]);
      break;
    case 3:  // Animation Speed
      animSpeedIdx = constrain(animSpeedIdx + delta, 0, 2);
      animSpeed = ANIM_SPEED_VALUES[animSpeedIdx];
      break;
    case 4:  // Study Duration
      pomoStudyMinutes = constrain(pomoStudyMinutes + (delta * 5), 5, 60);
      syncPomodoroDurations();
      break;
    case 5:  // Break Duration
      pomoBreakMinutes = constrain(pomoBreakMinutes + delta, 1, 20);
      syncPomodoroDurations();
      break;
  }
}

void getSettingValueText(int index, char* buf, size_t bufSize) {
  switch (index) {
    case 0: snprintf(buf, bufSize, "%s", STYLE_NAMES[currentStyle]); break;
    case 1:
      snprintf(buf, bufSize, "%s", mixedExprMode ? "Mixed" : EXPR_NAMES[preferredExpr]);
      break;
    case 2: snprintf(buf, bufSize, "%s", BRIGHTNESS_NAMES[brightnessIdx]); break;
    case 3: snprintf(buf, bufSize, "%s", ANIM_SPEED_NAMES[animSpeedIdx]); break;
    case 4: snprintf(buf, bufSize, "%dm", pomoStudyMinutes); break;
    case 5: snprintf(buf, bufSize, "%dm", pomoBreakMinutes); break;
    default: buf[0] = '\0'; break;
  }
}

void handleTouchInEyesIdle(TouchEvent evt, unsigned long now) {
  if (evt == TOUCH_LEFT_SHORT || evt == TOUCH_RIGHT_SHORT) {
    if (now - lastIdleTapMs <= MULTI_TAP_WINDOW_MS) {
      idleTapCount++;
    } else {
      idleTapCount = 1;
    }
    lastIdleTapMs = now;

    if (idleTapCount == 1) {
      // Single tap: look toward the touched side + blink
      int lookX = (evt == TOUCH_LEFT_SHORT) ? -11 : 11;
      triggerEyeReaction(EXPR_NORMAL, lookX, 0, 1200, false, now);
      triggerBlinkNow();
    } else if (idleTapCount == 2) {
      // 2 rapid taps: happy petting reaction
      triggerEyeReaction(EXPR_HAPPY, 0, -2, 2000, true, now);
    } else if (idleTapCount == 3) {
      // 3 rapid taps: annoyed / angry reaction with grumpy shake
      triggerEyeReaction(EXPR_ANGRY, 0, 0, 2000, false, now, true, false);
    } else {
      // 4+ rapid taps: overwhelmed -> sad & crying with animated tears
      triggerEyeReaction(EXPR_SAD, 0, 5, 2600, false, now, false, true);
      idleTapCount = 0;
    }
  } else if (evt == TOUCH_SELECT) {
    // Long touch (~0.65s) on either sensor: gentle petting -> happy bounce
    idleTapCount = 0;
    triggerEyeReaction(EXPR_HAPPY, 0, -2, 1800, true, now);
  }
}

void handleTouchInMainMenu(TouchEvent evt, unsigned long now) {
  if (evt == TOUCH_LEFT_SHORT) {
    mainMenuIndex = (mainMenuIndex - 1 + MAIN_MENU_COUNT) % MAIN_MENU_COUNT;
    updateListScroll(mainMenuIndex, mainMenuScroll, MAIN_MENU_COUNT);
  } else if (evt == TOUCH_RIGHT_SHORT) {
    mainMenuIndex = (mainMenuIndex + 1) % MAIN_MENU_COUNT;
    updateListScroll(mainMenuIndex, mainMenuScroll, MAIN_MENU_COUNT);
  } else if (evt == TOUCH_SELECT) {
    switch (mainMenuIndex) {
      case 0:  // Eyes (Home)
        appState = APP_EYES_IDLE;
        triggerBlinkNow();
        break;
      case 1:  // Pet Mode (18 emoji reactions)
        openPetMode(now);
        appState = APP_PET_MODE;
        break;
      case 2:  // Pomodoro
        openPomodoro();
        appState = APP_POMODORO;
        break;
      case 3:  // Mini-Games
        openGamesMenu();
        appState = APP_GAMES_MENU;
        break;
      case 4:  // Settings
        openSettings();
        appState = APP_SETTINGS;
        break;
      case 5:  // Sleep
        appState = APP_SLEEP;
        setSleepMode(true, now);
        break;
    }
  }
}

void handleTouchInGamesMenu(TouchEvent evt, unsigned long now) {
  if (evt == TOUCH_LEFT_SHORT) {
    gamesMenuIndex = (gamesMenuIndex - 1 + GAMES_MENU_COUNT) % GAMES_MENU_COUNT;
  } else if (evt == TOUCH_RIGHT_SHORT) {
    gamesMenuIndex = (gamesMenuIndex + 1) % GAMES_MENU_COUNT;
  } else if (evt == TOUCH_SELECT) {
    if (gamesMenuIndex < GAME_COUNT) {
      startMiniGame((MiniGameType)gamesMenuIndex, now);
      appState = APP_GAME_PLAY;
    } else {
      appState = APP_MAIN_MENU;
    }
  }
}

void handleTouchInSettings(TouchEvent evt, unsigned long now) {
  if (settingsEditing) {
    if (evt == TOUCH_LEFT_SHORT) {
      stepSettingValue(settingsIndex, -1);
    } else if (evt == TOUCH_RIGHT_SHORT) {
      stepSettingValue(settingsIndex, 1);
    } else if (evt == TOUCH_SELECT) {
      settingsEditing = false;
    }
    return;
  }

  if (evt == TOUCH_LEFT_SHORT) {
    settingsIndex = (settingsIndex - 1 + SETTINGS_COUNT) % SETTINGS_COUNT;
    updateListScroll(settingsIndex, settingsScroll, SETTINGS_COUNT);
  } else if (evt == TOUCH_RIGHT_SHORT) {
    settingsIndex = (settingsIndex + 1) % SETTINGS_COUNT;
    updateListScroll(settingsIndex, settingsScroll, SETTINGS_COUNT);
  } else if (evt == TOUCH_SELECT) {
    if (settingsIndex <= 5) {
      settingsEditing = true;
    } else if (settingsIndex == 6) {
      appState = APP_SLEEP;
      setSleepMode(true, now);
    } else {
      appState = APP_MAIN_MENU;
    }
  }
}

void handleTouchInSleep(TouchEvent evt, unsigned long now) {
  if (evt == TOUCH_SELECT) {
    setSleepMode(false, now);
    appState = APP_EYES_IDLE;
  }
}

void drawMainMenu() {
  display.fillRect(0, 0, SCREEN_WIDTH, 12, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(4, 2);
  display.print("BYTEBUDDY");
  display.setCursor(110, 2);
  display.print("v1");

  for (int i = 0; i < 4; i++) {
    int itemIdx = mainMenuScroll + i;
    if (itemIdx >= MAIN_MENU_COUNT) break;

    int rowY = 15 + (i * 12);
    if (itemIdx == mainMenuIndex) {
      display.fillRoundRect(2, rowY, 118, 11, 2, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(6, rowY + 2);
      display.print("> ");
      display.print(MAIN_MENU_ITEMS[itemIdx]);
    } else {
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(6, rowY + 2);
      display.print("  ");
      display.print(MAIN_MENU_ITEMS[itemIdx]);
    }
  }

  display.setTextColor(SSD1306_WHITE);
  if (mainMenuScroll > 0) {
    display.setCursor(122, 16);
    display.print("^");
  }
  if (mainMenuScroll + 4 < MAIN_MENU_COUNT) {
    display.setCursor(122, 53);
    display.print("v");
  }
}

void drawSettingsScreen() {
  display.fillRect(0, 0, SCREEN_WIDTH, 12, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);

  if (settingsEditing) {
    char headerBuf[24];
    snprintf(headerBuf, sizeof(headerBuf), "EDIT: %s", SETTINGS_LABELS[settingsIndex]);
    drawCenteredText(headerBuf, 2, 1);

    char valBuf[16];
    getSettingValueText(settingsIndex, valBuf, sizeof(valBuf));

    char displayBuf[22];
    snprintf(displayBuf, sizeof(displayBuf), "< %s >", valBuf);

    display.setTextColor(SSD1306_WHITE);
    if (settingsIndex == 0 || settingsIndex == 1) {
      // Live eye preview for Style / Expression (cycles emotions live when Mixed is selected)
      Expression previewExpr = mixedExprMode ? (Expression)((millis() / 1000) % EXPR_COUNT) : preferredExpr;
      drawSingleEye(EYE_CENTER_X - 15, 25, currentStyle, previewExpr, 1.0f, true, 0.65f);
      drawSingleEye(EYE_CENTER_X + 15, 25, currentStyle, previewExpr, 1.0f, false, 0.65f);
      drawCenteredText(displayBuf, 41, 1);
      drawCenteredText("L:<  R:>  Hold:Done", 54, 1);
    } else {
      drawCenteredText(displayBuf, 26, 2);
      drawCenteredText("L:-  R:+  Hold:Done", 54, 1);
    }
    return;
  }

  drawCenteredText("SETTINGS", 2, 1);

  for (int i = 0; i < 4; i++) {
    int itemIdx = settingsScroll + i;
    if (itemIdx >= SETTINGS_COUNT) break;

    int rowY = 15 + (i * 12);
    char valBuf[12];
    getSettingValueText(itemIdx, valBuf, sizeof(valBuf));

    if (itemIdx == settingsIndex) {
      display.fillRoundRect(2, rowY, 118, 11, 2, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }

    display.setCursor(5, rowY + 2);
    display.print(SETTINGS_LABELS[itemIdx]);

    if (valBuf[0] != '\0') {
      display.setCursor(74, rowY + 2);
      display.print(valBuf);
    }
  }

  display.setTextColor(SSD1306_WHITE);
  if (settingsScroll > 0) {
    display.setCursor(122, 16);
    display.print("^");
  }
  if (settingsScroll + 4 < SETTINGS_COUNT) {
    display.setCursor(122, 53);
    display.print("v");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== ByteBuddy V1 (Final) ===");

  randomSeed(analogRead(0));

  initTouch();
  if (!initDisplay()) {
    while (true) { delay(1000); }
  }

  setOledBrightness(BRIGHTNESS_VALUES[brightnessIdx]);

  unsigned long now = millis();
  initEyes(now);
  lastFrameMs = now;
}

void loop() {
  unsigned long now = millis();
  setTouchGameMode(appState == APP_GAME_PLAY);
  TouchEvent evt = pollTouchEvents(now);

  // Keep Pomodoro ticking even if you switch screens; pop up celebration when done
  if (updatePomodoro(now)) {
    appState = APP_POMODORO;
  }

  if (appState == APP_GAME_PLAY) {
    handleGamePerLoopInput();
  }

  // Universal 3-second dual hold returns to Main Menu from anywhere
  if (evt == TOUCH_HOME_MENU) {
    if (isSleepingMode()) {
      setSleepMode(false, now);
    }
    settingsEditing = false;
    appState = APP_MAIN_MENU;
    mainMenuIndex = 0;
    updateListScroll(mainMenuIndex, mainMenuScroll, MAIN_MENU_COUNT);
  } else if (evt != TOUCH_NONE) {
    switch (appState) {
      case APP_EYES_IDLE:
        handleTouchInEyesIdle(evt, now);
        break;
      case APP_MAIN_MENU:
        handleTouchInMainMenu(evt, now);
        break;
      case APP_PET_MODE:
        handleTouchInPetMode(evt, now);
        break;
      case APP_POMODORO:
        handleTouchInPomodoro(evt, now);
        break;
      case APP_GAMES_MENU:
        handleTouchInGamesMenu(evt, now);
        break;
      case APP_GAME_PLAY:
        handleTouchInActiveGame(evt, now);
        break;
      case APP_SETTINGS:
        handleTouchInSettings(evt, now);
        break;
      case APP_SLEEP:
        handleTouchInSleep(evt, now);
        break;
    }
  }

  // Non-blocking ~40 FPS display & animation update
  if (now - lastFrameMs >= FRAME_INTERVAL_MS) {
    lastFrameMs = now;

    if (appState == APP_EYES_IDLE || appState == APP_SLEEP) {
      updateEyes(now);
    } else if (appState == APP_PET_MODE) {
      updatePetMode(now);
    } else if (appState == APP_GAME_PLAY) {
      updateActiveGame(now);
    }

    display.clearDisplay();

    switch (appState) {
      case APP_EYES_IDLE:
      case APP_SLEEP:
        drawEyes(now);
        break;
      case APP_MAIN_MENU:
        drawMainMenu();
        break;
      case APP_PET_MODE:
        drawPetMode(now);
        break;
      case APP_POMODORO:
        drawPomodoroScreen(now);
        break;
      case APP_GAMES_MENU:
        drawGamesMenu();
        break;
      case APP_GAME_PLAY:
        drawActiveGame();
        break;
      case APP_SETTINGS:
        drawSettingsScreen();
        break;
    }

    float holdProg = getDualHoldProgress(now);
    if (holdProg > 0.0f) {
      drawDualHoldOverlay(holdProg);
    }

    display.display();
  }
}