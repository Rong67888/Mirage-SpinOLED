# SpinOLED

Mirage 项目 - 旋转 OLED 显示模块

## 硬件

- ESP32-C3 Super Mini (主控)
- 0.96" OLED 128x64 (SSD1306, I2C)

## 接线

| OLED | ESP32-C3 |
|------|----------|
| GND  | GND      |
| VCC  | 3.3V     |
| SCL  | GPIO9    |
| SDA  | GPIO8    |

## 软件

- PlatformIO + Arduino
- Adafruit SSD1306 + GFX 库

## 切片工具

`slice_model.py` - 把 3D 模型 (.stl/.obj/.ply) 自动切片成 24 帧 frames.h

用法:
pip install trimesh numpy pillow
python slice_model.py model.stl out

## 状态

- [x] 仓库建好
- [ ] OLED Hello World
- [ ] 24 帧切片轮播
- [ ] 接电机做 POV