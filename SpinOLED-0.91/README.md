# Mirage · SpinOLED

旋转 OLED 视觉暂存（POV）显示模块。OLED 屏装在旋转机构上，通过逐帧显示 3D 模型的体积切片，利用人眼视觉暂存在空中"画"出立体图像。

本仓库为 **0.96″ 版本**（128×64）。

---

## 原理

显示屏是一片过中心轴的竖直平面。电机带动它绕轴旋转，转到角度 φ 时，屏上每个像素对应 3D 空间里的一个点 `(r·cosφ, r·sinφ, z)`。该点若落在模型实体内部，则点亮。

把一圈拆成 24 个角度，逐角度算出"这一片切到模型实体的哪些位置"，就得到 24 张切片帧。电机转动时屏幕快速轮播这 24 帧，人眼便看到一个完整的立体像。

> 注意：每一帧是模型的**体积剖面**，不是剪影投影。所以单看任何一帧都不像完整的物体外形，这是 POV 切片显示的固有特性，属正常现象。

---

## 硬件

| 部件 | 型号 / 规格 |
|------|------------|
| 显示主控 | ESP32-C3 Super Mini |
| 显示屏 | 0.96″ OLED 128×64（SSD1306，I2C） |
| 电机主控 | LOLIN D32（运行 SimpleFOC） |
| 磁编码器 | AS5600（I2C） |
| 旋转结构 | 滑环供电 |

### OLED 接线（ESP32-C3）

| OLED | ESP32-C3 |
|------|----------|
| VCC | 3.3V |
| GND | G |
| SCL | GPIO9 |
| SDA | GPIO8 |

I2C 地址：0x3C（固件启动时自动扫描）

---

## 软件结构

```
Mirage-SpinOLED/
├── src/
│   ├── main.cpp          # 固件主程序（永不改动，只读 frames.h 轮播）
│   └── frames.h          # 当前生效的切片数据（每换模型替换此文件）
├── frames_archive/        # 各模型切片归档
│   ├── frames_cube.h
│   ├── frames_circle.h
│   ├── frames_monkey.h
│   └── frames_monkeyl.h
├── slice_model.py         # 切片器：STL → frames.h + 预览 PNG
├── make_cube.py           # 用代码生成立方体 STL
├── make_sphere.py         # 用代码生成球体 STL
├── monkeyl.stl            # 示例模型
├── platformio.ini
└── README.md
```

设计原则：`main.cpp` 固定不动，每个模型只是一份不同的 `frames.h`。换模型 = 换 `frames.h` + 重新烧录。

---

## 使用流程

### 1. 准备模型

- 用代码生成：`python make_cube.py`（或 `make_sphere.py`）
- 或自备模型：任意 `.stl` / `.obj`，需为**封闭实体**（Blender 里可用 Voxel Remesh 将空壳转为实心）

### 2. 切片

```bash
python slice_model.py 模型.stl out
```

依赖：`pip install trimesh numpy pillow`

输出在 `out/`：`frames.h` + 24 张 `slice_XX.png` 预览图。先看预览图确认形状无误（有黑边、各帧不同），再继续。

### 3. 套用切片

```bash
copy out\frames.h src\frames.h
```

### 4. 编译烧录

PlatformIO → `esp32-c3-devkitm-1` → General → Upload

---

## 电机控制

电机端为独立工程（SimpleFOC，LOLIN D32）。烧录后通过串口（115200，行尾 LF）发送命令：

| 命令 | 作用 |
|------|------|
| `V20` | 速度模式，20 rad/s 持续旋转 |
| `T6.28` | 位置模式，转到指定弧度 |

转速需与显示帧率配合调节，以获得清晰、无残影的 POV 效果。

---

## 切片参数（slice_model.py）

| 参数 | 当前值 | 说明 |
|------|--------|------|
| `N_SLICES` | 24 | 一圈切片数（= 固件 FRAME_COUNT） |
| `WIDTH` | 128 | 显示宽度（径向像素） |
| `HEIGHT` | 64 | 显示高度（沿轴像素） |
| `ROTATE_X` | 0 | 模型若 Y 朝上，设 ±90 转为 Z 朝上 |
