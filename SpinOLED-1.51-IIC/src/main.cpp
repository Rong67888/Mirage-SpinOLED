/*
 * oled_frames (自动扫描地址版) — 在 SSD1309 OLED 上显示切片 frames.h
 * 把 slice_model.py(128x64)生成的 frames.h 放在同目录 src/
 * 库: U8g2
 */
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <esp_now.h>
#include "frames.h"

// ===== 1.51 寸透明 OLED 单屏接线 =====
#define SDA_PIN_A 4
#define SCL_PIN_A 5
#define OLED_W    128
#define OLED_RAM_H 64
#define OLED_VISIBLE_H 56
#define OLED_Y_OFFSET ((OLED_RAM_H - OLED_VISIBLE_H) / 2)
// =================================
#define FRAME_MS  0
#define I2C_CLOCK 100000
#define DEFAULT_DISPLAY_STEPS 16
#define SYNC_IN_PIN 10

// SSD1309 内部是 128x64 RAM，1.51 寸透明屏可见区域约为 128x56。
// 1.51 寸透明 SSD1309 常用 NONAME2 初始化时序。
U8G2_SSD1309_128X64_NONAME2_F_HW_I2C displayA(
    U8G2_R0, U8X8_PIN_NONE, SCL_PIN_A, SDA_PIN_A);

struct SyncPacket {
  uint32_t seq;
  uint8_t step;
};

const int FRAME_H = sizeof(frames[0])    / sizeof(frames[0][0]);
const int FRAME_W = sizeof(frames[0][0]) / sizeof(frames[0][0][0]);

uint8_t foundAddrA = 0;
bool    oledOKA    = false;
int displaySteps = DEFAULT_DISPLAY_STEPS;
int currentStep = 0;
int extraDelayUs = 0;
volatile bool syncRequested = false;
volatile unsigned long syncPulseAt = 0;
unsigned long lastStatusAt = 0;
bool syncLocked = false;
unsigned long syncCount = 0;
unsigned long lastSyncSeenAt = 0;
unsigned long nextFreeRunAt = 0;
volatile bool wirelessSyncRequested = false;
volatile uint8_t wirelessStep = 0;

void onWirelessSync(const uint8_t *mac, const uint8_t *data, int len) {
  if (len != sizeof(SyncPacket)) return;

  SyncPacket packet;
  memcpy(&packet, data, sizeof(packet));
  wirelessStep = packet.step;
  wirelessSyncRequested = true;
}

void IRAM_ATTR onSyncPulse() {
  syncPulseAt = micros();
  syncRequested = true;
}

void resetPhase() {
  currentStep = 0;
}

void updateFrameInterval() {
}

void printStatus() {
  Serial.printf("status: steps=%d, extraDelayUs=%d, sync=%s, rev=%.2f ms, frame=%.2f ms\n",
                displaySteps,
                extraDelayUs,
                syncLocked ? "locked" : "free",
                0.0,
                0.0);
  Serial.println("commands: S10/S12 set steps, D500 set delay us, +/- delay, > faster, < slower, 0 reset phase, ? status");
}

void processCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd == "?") {
    printStatus();
  } else if (cmd == "+") {
    extraDelayUs += 100;
    updateFrameInterval();
    printStatus();
  } else if (cmd == "-") {
    extraDelayUs = max(0, extraDelayUs - 100);
    updateFrameInterval();
    printStatus();
  } else if (cmd == ">") {
    displaySteps = max(4, displaySteps - 1);
    updateFrameInterval();
    resetPhase();
    printStatus();
  } else if (cmd == "<") {
    displaySteps = min(FRAME_COUNT, displaySteps + 1);
    updateFrameInterval();
    resetPhase();
    printStatus();
  } else if (cmd == "0") {
    resetPhase();
    Serial.println("phase reset");
  } else if (cmd[0] == 'S' || cmd[0] == 's') {
    int value = cmd.substring(1).toInt();
    if (value >= 4 && value <= FRAME_COUNT) {
      displaySteps = value;
      updateFrameInterval();
      resetPhase();
      printStatus();
    } else {
      Serial.println("S value must be 4..24");
    }
  } else if (cmd[0] == 'D' || cmd[0] == 'd') {
    int value = cmd.substring(1).toInt();
    if (value >= 0 && value <= 20000) {
      extraDelayUs = value;
      updateFrameInterval();
      resetPhase();
      printStatus();
    } else {
      Serial.println("D value must be 0..20000 us");
    }
  } else {
    Serial.println("unknown command; send ? for help");
  }
}

void handleSerial() {
  static String buffer = "";

  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      processCommand(buffer);
      buffer = "";
    } else if (c == '+' || c == '-' || c == '>' || c == '<' || c == '?' || c == '0') {
      if (buffer.length() > 0) {
        processCommand(buffer);
        buffer = "";
      }
      processCommand(String(c));
    } else {
      buffer += c;
    }
  }
}

void selectI2CPins(uint8_t sda, uint8_t scl) {
  Wire.end();
  delay(2);
  Wire.begin(sda, scl);
  Wire.setClock(I2C_CLOCK);
}

uint8_t scanI2COnPins(uint8_t sda, uint8_t scl) {
  selectI2CPins(sda, scl);
  uint8_t found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) found = a;
  }
  return found;
}

void sendOledCommand(uint8_t cmd) {
  Wire.beginTransmission(foundAddrA);
  Wire.write(0x00);
  Wire.write(cmd);
  Wire.endTransmission();
}

void sendOledCommand2(uint8_t cmd, uint8_t value) {
  Wire.beginTransmission(foundAddrA);
  Wire.write(0x00);
  Wire.write(cmd);
  Wire.write(value);
  Wire.endTransmission();
}

void forcePanelOnTest() {
  selectI2CPins(SDA_PIN_A, SCL_PIN_A);

  // SSD1306/SSD1309 compatible commands: display on, max contrast,
  // then "entire display on" so panel lights independent of frame RAM.
  sendOledCommand(0xAE);
  sendOledCommand2(0x81, 0xFF);
  sendOledCommand2(0xD9, 0xF1);
  sendOledCommand(0xA6);
  sendOledCommand(0xAF);
  sendOledCommand(0xA5);

  Serial.println(">> 强制整屏点亮测试: 现在屏幕应全亮 8 秒");
  delay(8000);

  sendOledCommand(0xA4);
}

void showBootTest() {
  char addressText[16];
  snprintf(addressText, sizeof(addressText), "I2C 0x%02X", foundAddrA);

  displayA.clearBuffer();
  displayA.drawFrame(0, OLED_Y_OFFSET, OLED_W, OLED_VISIBLE_H);
  displayA.drawLine(0, OLED_Y_OFFSET, OLED_W - 1,
                    OLED_Y_OFFSET + OLED_VISIBLE_H - 1);
  displayA.drawLine(OLED_W - 1, OLED_Y_OFFSET, 0,
                    OLED_Y_OFFSET + OLED_VISIBLE_H - 1);
  displayA.setFont(u8g2_font_6x12_tf);
  displayA.drawStr(40, OLED_Y_OFFSET + 23, "OLED OK");
  displayA.drawStr(34, OLED_Y_OFFSET + 39, addressText);
  displayA.sendBuffer();
}

void copyFrameToDisplay(int f) {
  displayA.clearBuffer();
  for (int y = 0; y < FRAME_H; y++) {
    // frames.h 是 64 行，只显示中间 56 行到透明可见区。
    if (y < OLED_Y_OFFSET || y >= OLED_Y_OFFSET + OLED_VISIBLE_H) continue;
    for (int x = 0; x < FRAME_W; x++) {
      if (frames[f][y][x]) {
        displayA.drawPixel(x, y);
      }
    }
  }
  displayA.sendBuffer();
}

void showFrame(int f) {
  if (oledOKA) {
    copyFrameToDisplay(f);
  }
}

void handleSyncPulse() {
  if (!syncRequested && !wirelessSyncRequested) return;

  if (wirelessSyncRequested) {
    wirelessSyncRequested = false;
    currentStep = wirelessStep % displaySteps;
  }

  syncRequested = false;
  syncLocked = true;
  syncCount++;
  lastSyncSeenAt = micros();

  int frameIndex = (currentStep * FRAME_COUNT) / displaySteps;
  showFrame(frameIndex);
  currentStep = (currentStep + 1) % displaySteps;
}

void setupWirelessSync() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_recv_cb(onWirelessSync);
  Serial.print("ESP-NOW ready, OLED MAC: ");
  Serial.println(WiFi.macAddress());
}

void setup() {
  Serial.begin(115200);
  // ESP32-C3 原生 USB 会在复位时重新枚举。等待串口监视器，
  // 避免启动日志在 VS Code 重连端口之前全部丢失。
  unsigned long serialWaitStartedAt = millis();
  while (!Serial && millis() - serialWaitStartedAt < 10000) {
    delay(10);
  }
  delay(250);
  Serial.println();
  Serial.println("=== Mirage SpinOLED SSD1309 startup ===");
  Serial.printf("board pins: SDA=%d SCL=%d, I2C=%lu Hz\n",
                SDA_PIN_A, SCL_PIN_A, (unsigned long)I2C_CLOCK);

  setupWirelessSync();
  pinMode(SYNC_IN_PIN, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(SYNC_IN_PIN), onSyncPulse, RISING);
  foundAddrA = scanI2COnPins(SDA_PIN_A, SCL_PIN_A);
  Serial.printf(">> I2C-A 扫描(SDA=%d SCL=%d): 找到地址 0x%02X\n", SDA_PIN_A, SCL_PIN_A, foundAddrA);

  if (foundAddrA) {
    selectI2CPins(SDA_PIN_A, SCL_PIN_A);
    displayA.setI2CAddress(foundAddrA << 1);
    displayA.setBusClock(I2C_CLOCK);
    displayA.begin();
    displayA.setPowerSave(0);
    displayA.setContrast(255);
    oledOKA = true;
    Serial.println(">> OLED-A 初始化: SSD1309 / 128x64 RAM / 128x56 可见区");
    forcePanelOnTest();
    showBootTest();
    Serial.println(">> 屏幕应显示 OLED OK 自检图案 3 秒");
    delay(3000);
  }

  if (oledOKA) {
    Serial.printf(">> OLED 显示模式   帧数=%d  每帧=%dx%d\n", FRAME_COUNT, FRAME_W, FRAME_H);
    nextFreeRunAt = micros();
    printStatus();
  }
}

void loop() {
  handleSerial();
  handleSyncPulse();

  if (oledOKA) {
    unsigned long now = micros();
    bool syncTimedOut = lastSyncSeenAt == 0 || now - lastSyncSeenAt > 300000;
    if (syncTimedOut) {
      syncLocked = false;
      if ((long)(now - nextFreeRunAt) >= 0) {
        int frameIndex = (currentStep * FRAME_COUNT) / displaySteps;
        showFrame(frameIndex);
        currentStep = (currentStep + 1) % displaySteps;
        nextFreeRunAt = micros() + 13000 + extraDelayUs;
      }
    }

    if (now - lastStatusAt > 1000000) {
      lastStatusAt = now;
      if (syncLocked) {
        Serial.printf("angle-step sync: pulses=%lu, steps=%d\n", syncCount, displaySteps);
      } else {
        Serial.println("waiting for sync pulse...");
      }
    }
  } else {
    Serial.printf(">> 没连上 OLED. 检查 VCC/GND/SDA/SCL; SDA->%d SCL->%d 地址=0x%02X\n",
                  SDA_PIN_A, SCL_PIN_A, foundAddrA);
    delay(1000);
  }
}
