/*
 * SpinOLED - Mirage 项目 OLED 显示模块
 * 
 * 硬件: ESP32-C3 Super Mini + 0.96" OLED 128x64 (SSD1306, I2C)
 * 
 * I2C 接线 (默认):
 *   OLED SDA → ESP32-C3 GPIO8
 *   OLED SCL → ESP32-C3 GPIO9
 *   OLED VCC → ESP32-C3 3.3V
 *   OLED GND → ESP32-C3 GND
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// === OLED 配置 ===
#define SCREEN_WIDTH    128
#define SCREEN_HEIGHT   64
#define OLED_RESET      -1
#define OLED_ADDRESS    0x3C

// === I2C 引脚 (ESP32-C3 Super Mini) ===
#define I2C_SDA         8
#define I2C_SCL         9

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
    Serial.begin(115200);
    delay(1500);
    
    Serial.println();
    Serial.println("============================");
    Serial.println("     SpinOLED 启动");
    Serial.println("============================");
    
    Wire.begin(I2C_SDA, I2C_SCL);
    Serial.printf("I2C: SDA=GPIO%d, SCL=GPIO%d\n", I2C_SDA, I2C_SCL);
    
    if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("X SSD1306 初始化失败! 检查接线");
        while(1) delay(100);
    }
    Serial.println("V OLED 初始化成功");
    
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.println("Mirage");
    
    display.setTextSize(1);
    display.setCursor(0, 25);
    display.println("SpinOLED v0.1");
    display.setCursor(0, 40);
    display.println("ESP32-C3 + SSD1306");
    display.setCursor(0, 55);
    display.println("Ready.");
    
    display.display();
    
    Serial.println("欢迎页显示完成");
}

void loop() {
    // 待开发
}