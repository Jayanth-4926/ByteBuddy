#ifndef DISPLAY_H
#define DISPLAY_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
uint8_t oledBrightness = 200;  // 0..255 OLED contrast

uint8_t detectOledAddress() {
  uint8_t candidates[2] = {0x3C, 0x3D};
  for (int i = 0; i < 2; i++) {
    Wire.beginTransmission(candidates[i]);
    if (Wire.endTransmission() == 0) {
      return candidates[i];
    }
  }
  return 0;
}

void setOledBrightness(uint8_t contrast) {
  oledBrightness = contrast;
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(oledBrightness);
}

bool initDisplay() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(400000);  // 400 kHz Fast I2C for smooth animation

  uint8_t addr = detectOledAddress();
  if (addr == 0) {
    Serial.println("ERROR: No OLED found at 0x3C or 0x3D.");
    return false;
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, addr, true, false)) {
    Serial.println("ERROR: SSD1306 initialization failed.");
    return false;
  }

  setOledBrightness(oledBrightness);
  display.setTextColor(SSD1306_WHITE);

  Serial.print("OLED initialized at 0x");
  Serial.println(addr, HEX);
  return true;
}

void drawCenteredText(const char* text, int y, uint8_t textSize) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(textSize);
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  int x = (SCREEN_WIDTH - (int)w) / 2;
  if (x < 0) x = 0;
  display.setCursor(x, y);
  display.print(text);
}

void drawDualHoldOverlay(float progress) {
  if (progress <= 0.0f) return;

  display.fillRect(0, 44, SCREEN_WIDTH, 20, SSD1306_BLACK);
  display.drawLine(0, 44, SCREEN_WIDTH - 1, 44, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  drawCenteredText("Hold for Main Menu", 46, 1);

  display.drawRect(8, 56, 112, 7, SSD1306_WHITE);
  int fillW = (int)(108 * constrain(progress, 0.0f, 1.0f));
  if (fillW > 0) {
    display.fillRect(10, 58, fillW, 3, SSD1306_WHITE);
  }
}

#endif
