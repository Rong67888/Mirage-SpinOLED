/*
 * oled_frames (自动扫描地址版) — 在 SSD1306 OLED 上显示切片 frames.h
 * 把 slice_model.py(128x64)生成的 frames.h 放在同目录 src/
 * 库: Adafruit SSD1306 + Adafruit GFX
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "frames.h"

// ===== 接线:你接的是 8 和 9 =====
#define SDA_PIN   8
#define SCL_PIN   9
#define OLED_W    128
#define OLED_H    64
// =================================

#define FRAME_MS  60

Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);

const int FRAME_H = sizeof(frames[0])    / sizeof(frames[0][0]);
const int FRAME_W = sizeof(frames[0][0]) / sizeof(frames[0][0][0]);

uint8_t foundAddr = 0;
bool    oledOK    = false;

void showFrame(int f) {
  display.clearDisplay();
  for (int y = 0; y < FRAME_H; y++)
    for (int x = 0; x < FRAME_W; x++)
      if (frames[f][y][x]) display.drawPixel(x, y, SSD1306_WHITE);
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(2000);                       // 等 USB 重连好, 否则打印会丢
  Wire.begin(SDA_PIN, SCL_PIN);

  // 自动扫描 I2C, 找 OLED 的真实地址
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) foundAddr = a;
  }
  Serial.printf(">> I2C 扫描: 找到地址 0x%02X  (0x00 = 啥也没找到)\n", foundAddr);

  if (foundAddr) {
    oledOK = display.begin(SSD1306_SWITCHCAPVCC, foundAddr);
    Serial.printf(">> OLED 初始化: %s   帧数=%d  每帧=%dx%d\n",
                  oledOK ? "成功" : "失败", FRAME_COUNT, FRAME_W, FRAME_H);
  }
}

void loop() {
  static int f = 0;
  if (oledOK) {
    showFrame(f);
    f = (f + 1) % FRAME_COUNT;
    delay(FRAME_MS);
  } else {
    // 没连上就每秒重报一次, 方便在串口里看到
    Serial.printf(">> 没连上 OLED (扫到地址=0x%02X). 检查: VCC->3.3, GND->G, SDA->8, SCL->9, 接触是否良好\n", foundAddr);
    delay(1000);
  }
}