#ifndef GAMES_H
#define GAMES_H

#include <math.h>
#include "Display.h"
#include "TouchControl.h"

enum MiniGameType {
  GAME_PADDLE = 0,
  GAME_DINO,
  GAME_CATCH,
  GAME_COUNT
};

const int GAMES_MENU_COUNT = 4;  // 3 games + Back
const char* GAMES_MENU_ITEMS[GAMES_MENU_COUNT] = {
  "Paddle Ball",
  "Dino Runner",
  "Catch Game",
  "< Back"
};

MiniGameType activeGame = GAME_PADDLE;
int gamesMenuIndex      = 0;

// Shared game state
int gameScore        = 0;
bool gameOver        = false;
bool gameWaitRelease = false;

// Per-game session high scores
int paddleBest = 0;
int dinoBest   = 0;
int catchBest  = 0;

// =========================================================
// 1. PADDLE BALL STATE
// =========================================================
const int PADDLE_Y = 58;
const int PADDLE_W = 26;
const int PADDLE_H = 4;
const float PADDLE_SPEED = 3.1f;
const int BALL_R = 2;

float paddleX = 51.0f;
float ballX   = 64.0f;
float ballY   = 40.0f;
float ballVX  = 1.10f;
float ballVY  = -1.27f;

// =========================================================
// 2. DINO RUNNER STATE
// =========================================================
struct DinoObstacle {
  bool active;
  float x;
  int w;
  int h;
  int kind;
  bool scored;
};

const int DINO_GROUND_Y = 56;
const int DINO_X        = 18;
const int DINO_W        = 10;
const int DINO_H        = 14;
const float DINO_JUMP_V = -4.2f;
const float DINO_GRAV   = 0.28f;
const int MAX_DINO_OBS  = 4;

float dinoBottomY    = DINO_GROUND_Y;
float dinoVY         = 0.0f;
bool dinoJumping     = false;
bool dinoJumpQueued  = false;
int dinoRunTick      = 0;
int dinoGroundScroll = 0;
float dinoObsSpeed   = 2.2f;
float dinoSpawnGap   = 45.0f;
DinoObstacle dinoObs[MAX_DINO_OBS];

// =========================================================
// 3. CATCH GAME STATE
// =========================================================
struct CatchItem {
  bool active;
  float x;
  float y;
  float speed;
  bool isBomb;
};

const int BASKET_W     = 22;
const int BASKET_H     = 6;
const int BASKET_Y     = 56;
const float BASKET_SPD = 3.2f;
const int MAX_CATCH    = 5;
const int CATCH_SIZE   = 7;

float basketX             = 53.0f;
int catchLives            = 3;
int catchFlashFrames      = 0;
unsigned long catchLastSpawn = 0;
CatchItem catchItems[MAX_CATCH];

// =========================================================
// RESET HELPERS
// =========================================================
void resetPaddleBall() {
  paddleX = (SCREEN_WIDTH - PADDLE_W) / 2.0f;
  ballX   = 64.0f;
  ballY   = 40.0f;
  ballVX  = (random(0, 2) == 0) ? -1.10f : 1.10f;
  ballVY  = -1.27f;
}

void resetDinoRunner() {
  dinoBottomY      = DINO_GROUND_Y;
  dinoVY           = 0.0f;
  dinoJumping      = false;
  dinoJumpQueued   = false;
  dinoRunTick      = 0;
  dinoGroundScroll = 0;
  dinoObsSpeed     = 2.2f;
  dinoSpawnGap     = 45.0f;
  for (int i = 0; i < MAX_DINO_OBS; i++) {
    dinoObs[i].active = false;
  }
}

void resetCatchGame(unsigned long now) {
  basketX          = (SCREEN_WIDTH - BASKET_W) / 2.0f;
  catchLives       = 3;
  catchFlashFrames = 0;
  catchLastSpawn   = now;
  for (int i = 0; i < MAX_CATCH; i++) {
    catchItems[i].active = false;
  }
}

void startMiniGame(MiniGameType type, unsigned long now) {
  activeGame      = type;
  gameScore       = 0;
  gameOver        = false;
  gameWaitRelease = true;  // Wait for release of the long-press that launched the game

  if (type == GAME_PADDLE) {
    resetPaddleBall();
  } else if (type == GAME_DINO) {
    resetDinoRunner();
  } else if (type == GAME_CATCH) {
    resetCatchGame(now);
  }
}

// =========================================================
// PADDLE BALL UPDATE & DRAW
// =========================================================
void updatePaddleBall() {
  if (isLeftHeld() && !isRightHeld()) {
    paddleX -= PADDLE_SPEED;
  } else if (isRightHeld() && !isLeftHeld()) {
    paddleX += PADDLE_SPEED;
  }
  paddleX = constrain(paddleX, 2.0f, (float)(SCREEN_WIDTH - PADDLE_W - 2));

  ballX += ballVX;
  ballY += ballVY;

  if (ballX <= 3.0f) {
    ballX = 3.0f;
    ballVX = fabs(ballVX);
  } else if (ballX >= 124.0f) {
    ballX = 124.0f;
    ballVX = -fabs(ballVX);
  }

  if (ballY <= 13.0f) {
    ballY = 13.0f;
    ballVY = fabs(ballVY);
  }

  if (ballVY > 0.0f &&
      (ballY + BALL_R >= PADDLE_Y) &&
      (ballY - BALL_R <= PADDLE_Y + PADDLE_H) &&
      (ballX + BALL_R >= paddleX) &&
      (ballX - BALL_R <= paddleX + PADDLE_W)) {

    ballY = PADDLE_Y - BALL_R - 1;

    float speedScale = min(1.45f, 1.0f + (gameScore * 0.015f));
    ballVY = -1.27f * speedScale;

    float paddleCenter = paddleX + (PADDLE_W / 2.0f);
    float hitOffset = constrain((ballX - paddleCenter) / (PADDLE_W / 2.0f), -1.0f, 1.0f);
    ballVX = hitOffset * (1.60f * speedScale);
    if (fabs(ballVX) < 0.38f) {
      ballVX = (ballVX >= 0) ? 0.42f : -0.42f;
    }

    gameScore++;
    if (gameScore > paddleBest) paddleBest = gameScore;
  }

  if (ballY - BALL_R > SCREEN_HEIGHT) {
    gameOver = true;
    gameWaitRelease = true;
  }
}

void drawPaddleBall() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 1);
  display.print("Score:");
  display.print(gameScore);

  display.setCursor(76, 1);
  display.print("Best:");
  display.print(paddleBest);

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
  display.drawLine(0, 10, 0, 63, SSD1306_WHITE);
  display.drawLine(127, 10, 127, 63, SSD1306_WHITE);

  if (gameOver) {
    drawCenteredText("GAME OVER", 22, 1);
    display.setCursor(40, 34);
    display.print("Score: ");
    display.print(gameScore);
    drawCenteredText("Hold L/R to Retry", 48, 1);
  } else {
    display.fillRoundRect((int)round(paddleX), PADDLE_Y, PADDLE_W, PADDLE_H, 1, SSD1306_WHITE);
    display.fillCircle((int)round(ballX), (int)round(ballY), BALL_R, SSD1306_WHITE);
  }
}

// =========================================================
// DINO RUNNER UPDATE & DRAW
// =========================================================
int spawnDinoObstacle() {
  for (int i = 0; i < MAX_DINO_OBS; i++) {
    if (!dinoObs[i].active) {
      dinoObs[i].active = true;
      dinoObs[i].x = SCREEN_WIDTH + 2;
      dinoObs[i].scored = false;

      int kind = random(0, 3);
      dinoObs[i].kind = kind;
      if (kind == 0) {
        dinoObs[i].w = 6; dinoObs[i].h = 10;
      } else if (kind == 1) {
        dinoObs[i].w = 7; dinoObs[i].h = 15;
      } else {
        dinoObs[i].w = 13; dinoObs[i].h = 12;
      }
      return dinoObs[i].w;
    }
  }
  return 0;
}

float chooseDinoGap(float currentSpeed, int lastWidth) {
  float minSafeGap = (currentSpeed * 38.0f) + lastWidth;
  int roll = random(0, 100);
  if (roll < 35) return minSafeGap + random(0, 18);
  if (roll < 75) return minSafeGap + random(30, 75);
  return minSafeGap + random(105, 185);
}

void updateDinoRunner() {
  if (dinoJumpQueued && !dinoJumping) {
    dinoVY = DINO_JUMP_V;
    dinoJumping = true;
  }
  dinoJumpQueued = false;

  if (dinoJumping) {
    dinoBottomY += dinoVY;
    dinoVY += DINO_GRAV;
    if (dinoBottomY >= DINO_GROUND_Y) {
      dinoBottomY = DINO_GROUND_Y;
      dinoVY = 0.0f;
      dinoJumping = false;
    }
  } else {
    dinoRunTick++;
  }

  dinoObsSpeed = min(3.7f, 2.2f + (gameScore * 0.04f));
  dinoGroundScroll = (dinoGroundScroll + (int)round(dinoObsSpeed)) % 16;

  dinoSpawnGap -= dinoObsSpeed;
  if (dinoSpawnGap <= 0.0f) {
    int spawnedW = spawnDinoObstacle();
    dinoSpawnGap = chooseDinoGap(dinoObsSpeed, spawnedW);
  }

  int dinoTop    = (int)round(dinoBottomY) - DINO_H + 2;
  int dinoBottom = (int)round(dinoBottomY) - 1;
  int dinoLeft   = DINO_X + 2;
  int dinoRight  = DINO_X + DINO_W - 2;

  for (int i = 0; i < MAX_DINO_OBS; i++) {
    if (!dinoObs[i].active) continue;
    dinoObs[i].x -= dinoObsSpeed;

    int obsLeft   = (int)round(dinoObs[i].x) + 1;
    int obsRight  = (int)round(dinoObs[i].x) + dinoObs[i].w - 1;
    int obsTop    = DINO_GROUND_Y - dinoObs[i].h + 1;
    int obsBottom = DINO_GROUND_Y;

    if (dinoRight >= obsLeft && dinoLeft <= obsRight &&
        dinoBottom >= obsTop && dinoTop <= obsBottom) {
      gameOver = true;
      gameWaitRelease = true;
      return;
    }

    if (!dinoObs[i].scored && (dinoObs[i].x + dinoObs[i].w) < DINO_X) {
      dinoObs[i].scored = true;
      gameScore++;
      if (gameScore > dinoBest) dinoBest = gameScore;
    }

    if (dinoObs[i].x + dinoObs[i].w < -2) {
      dinoObs[i].active = false;
    }
  }
}

void drawSingleCactusSprite(int x, int w, int h) {
  int topY = DINO_GROUND_Y - h;
  int stemX = x + (w / 2) - 1;
  display.fillRect(stemX, topY, 3, h, SSD1306_WHITE);
  display.fillRect(x, topY + 3, w, 2, SSD1306_WHITE);
  display.fillRect(x, topY + 1, 2, 3, SSD1306_WHITE);
  display.fillRect(x + w - 2, topY + 2, 2, 3, SSD1306_WHITE);
}

void drawDinoRunner() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 1);
  display.print("Score:");
  display.print(gameScore);

  display.setCursor(76, 1);
  display.print("Best:");
  display.print(dinoBest);

  display.drawLine(0, DINO_GROUND_Y, 127, DINO_GROUND_Y, SSD1306_WHITE);
  for (int gx = -dinoGroundScroll; gx < 128; gx += 16) {
    display.drawLine(gx, DINO_GROUND_Y + 3, gx + 4, DINO_GROUND_Y + 3, SSD1306_WHITE);
  }

  // Draw Dino
  int topY = (int)round(dinoBottomY) - DINO_H;
  display.fillRect(DINO_X + 4, topY, 6, 5, SSD1306_WHITE);
  display.drawPixel(DINO_X + 8, topY + 1, SSD1306_BLACK);
  display.fillRect(DINO_X + 2, topY + 5, 6, 5, SSD1306_WHITE);
  display.fillRect(DINO_X, topY + 6, 2, 3, SSD1306_WHITE);

  if (dinoJumping) {
    display.fillRect(DINO_X + 2, topY + 10, 2, 3, SSD1306_WHITE);
    display.fillRect(DINO_X + 6, topY + 10, 2, 3, SSD1306_WHITE);
  } else if ((dinoRunTick / 4) % 2 == 0) {
    display.fillRect(DINO_X + 2, topY + 10, 2, 4, SSD1306_WHITE);
    display.fillRect(DINO_X + 6, topY + 10, 2, 2, SSD1306_WHITE);
  } else {
    display.fillRect(DINO_X + 2, topY + 10, 2, 2, SSD1306_WHITE);
    display.fillRect(DINO_X + 6, topY + 10, 2, 4, SSD1306_WHITE);
  }

  // Draw obstacles
  for (int i = 0; i < MAX_DINO_OBS; i++) {
    if (!dinoObs[i].active) continue;
    int ox = (int)round(dinoObs[i].x);
    if (dinoObs[i].kind == 2) {
      drawSingleCactusSprite(ox, 6, dinoObs[i].h);
      drawSingleCactusSprite(ox + 7, 6, dinoObs[i].h - 2);
    } else {
      drawSingleCactusSprite(ox, dinoObs[i].w, dinoObs[i].h);
    }
  }

  if (gameOver) {
    display.fillRect(24, 15, 80, 27, SSD1306_BLACK);
    display.drawRect(24, 15, 80, 27, SSD1306_WHITE);
    display.setCursor(37, 19);
    display.print("GAME OVER");
    display.setCursor(28, 30);
    display.print("Hold L/R:New");
  }
}

// =========================================================
// CATCH GAME UPDATE & DRAW
// =========================================================
void spawnCatchItem() {
  for (int i = 0; i < MAX_CATCH; i++) {
    if (!catchItems[i].active) {
      catchItems[i].active = true;
      catchItems[i].x = random(6, SCREEN_WIDTH - CATCH_SIZE - 6);
      catchItems[i].y = 11.0f;

      float speedBoost = min(0.75f, gameScore * 0.018f);
      catchItems[i].speed = 0.95f + speedBoost + (random(0, 25) / 100.0f);
      catchItems[i].isBomb = (gameScore >= 3) && (random(0, 100) < 22);
      return;
    }
  }
}

void updateCatchGame(unsigned long now) {
  if (catchFlashFrames > 0) catchFlashFrames--;

  if (isLeftHeld() && !isRightHeld()) {
    basketX -= BASKET_SPD;
  } else if (isRightHeld() && !isLeftHeld()) {
    basketX += BASKET_SPD;
  }
  basketX = constrain(basketX, 2.0f, (float)(SCREEN_WIDTH - BASKET_W - 2));

  unsigned long spawnInterval = max(550UL, 1100UL - (unsigned long)(gameScore * 16));
  if (now - catchLastSpawn >= spawnInterval) {
    catchLastSpawn = now;
    spawnCatchItem();
  }

  int bx = (int)round(basketX);
  for (int i = 0; i < MAX_CATCH; i++) {
    if (!catchItems[i].active) continue;
    catchItems[i].y += catchItems[i].speed;

    int ix = (int)round(catchItems[i].x);
    int iy = (int)round(catchItems[i].y);

    if (iy + CATCH_SIZE >= BASKET_Y && iy <= BASKET_Y + BASKET_H &&
        ix + CATCH_SIZE >= bx && ix <= bx + BASKET_W) {
      catchItems[i].active = false;
      if (catchItems[i].isBomb) {
        catchLives--;
        catchFlashFrames = 4;
      } else {
        gameScore++;
        if (gameScore > catchBest) catchBest = gameScore;
      }
      if (catchLives <= 0) {
        gameOver = true;
        gameWaitRelease = true;
        return;
      }
      continue;
    }

    if (iy >= SCREEN_HEIGHT) {
      catchItems[i].active = false;
      if (!catchItems[i].isBomb) {
        catchLives--;
        catchFlashFrames = 3;
        if (catchLives <= 0) {
          gameOver = true;
          gameWaitRelease = true;
          return;
        }
      }
    }
  }
}

void drawCatchGame() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(2, 1);
  display.print("S:");
  display.print(gameScore);

  for (int i = 0; i < 3; i++) {
    int lx = 54 + i * 7;
    if (i < catchLives) {
      display.fillRect(lx, 2, 5, 5, SSD1306_WHITE);
    } else {
      display.drawRect(lx, 2, 5, 5, SSD1306_WHITE);
    }
  }

  display.setCursor(82, 1);
  display.print("Best:");
  display.print(catchBest);

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  for (int i = 0; i < MAX_CATCH; i++) {
    if (!catchItems[i].active) continue;
    int cx = (int)round(catchItems[i].x) + (CATCH_SIZE / 2);
    int cy = (int)round(catchItems[i].y) + (CATCH_SIZE / 2);
    if (catchItems[i].isBomb) {
      display.drawLine(cx - 3, cy - 3, cx + 3, cy + 3, SSD1306_WHITE);
      display.drawLine(cx - 3, cy + 3, cx + 3, cy - 3, SSD1306_WHITE);
      display.drawCircle(cx, cy, 2, SSD1306_WHITE);
    } else {
      display.fillCircle(cx, cy, 3, SSD1306_WHITE);
      display.drawPixel(cx - 1, cy - 1, SSD1306_BLACK);
    }
  }

  int bx = (int)round(basketX);
  display.fillRect(bx, BASKET_Y + BASKET_H - 2, BASKET_W, 2, SSD1306_WHITE);
  display.fillRect(bx, BASKET_Y, 2, BASKET_H, SSD1306_WHITE);
  display.fillRect(bx + BASKET_W - 2, BASKET_Y, 2, BASKET_H, SSD1306_WHITE);

  if (catchFlashFrames > 0) {
    display.drawRect(0, 10, 128, 54, SSD1306_WHITE);
  }

  if (gameOver) {
    display.fillRect(22, 18, 84, 34, SSD1306_BLACK);
    display.drawRect(22, 18, 84, 34, SSD1306_WHITE);
    display.setCursor(37, 22);
    display.print("GAME OVER");
    display.setCursor(39, 32);
    display.print("Score: ");
    display.print(gameScore);
    display.setCursor(26, 42);
    display.print("Hold L/R:New");
  }
}

// =========================================================
// SHARED DISPATCH FOR MENU & ACTIVE GAME
// =========================================================
void openGamesMenu() {
  gamesMenuIndex = 0;
}

void drawGamesMenu() {
  display.fillRect(0, 0, SCREEN_WIDTH, 12, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);
  drawCenteredText("MINI-GAMES", 2, 1);

  for (int i = 0; i < GAMES_MENU_COUNT; i++) {
    int rowY = 15 + (i * 12);
    if (i == gamesMenuIndex) {
      display.fillRoundRect(2, rowY, 124, 11, 2, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(6, rowY + 2);
      display.print("> ");
      display.print(GAMES_MENU_ITEMS[i]);
    } else {
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(6, rowY + 2);
      display.print("  ");
      display.print(GAMES_MENU_ITEMS[i]);
    }
  }
}

void handleGamePerLoopInput() {
  if (!gameOver && activeGame == GAME_DINO) {
    if (!gameWaitRelease && (isLeftJustPressed() || isRightJustPressed())) {
      dinoJumpQueued = true;
    }
  }
}

void handleTouchInActiveGame(TouchEvent evt, unsigned long now) {
  if (gameOver && !gameWaitRelease && evt == TOUCH_SELECT) {
    startMiniGame(activeGame, now);
  }
}

void updateActiveGame(unsigned long now) {
  if (gameWaitRelease) {
    if (!isLeftHeld() && !isRightHeld()) {
      gameWaitRelease = false;
    }
  }

  if (gameOver) return;

  if (activeGame == GAME_PADDLE) {
    updatePaddleBall();
  } else if (activeGame == GAME_DINO) {
    updateDinoRunner();
  } else if (activeGame == GAME_CATCH) {
    updateCatchGame(now);
  }
}

void drawActiveGame() {
  if (activeGame == GAME_PADDLE) {
    drawPaddleBall();
  } else if (activeGame == GAME_DINO) {
    drawDinoRunner();
  } else if (activeGame == GAME_CATCH) {
    drawCatchGame();
  }
}

#endif
