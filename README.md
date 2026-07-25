# Mirage · SpinOLED

旋转 OLED 视觉暂存（POV）显示模块。OLED 屏装在旋转机构上，逐帧显示 3D 模型的体积切片，利用人眼视觉暂存在空中"画"出立体图像。

## 版本说明

本仓库包含两个分辨率版本，主程序逻辑相同，仅显示尺寸不同：

| 版本 | 位置 | 屏幕 | 分辨率 |
|------|------|------|--------|
| 1.51″ 透明 IIC | `SpinOLED-1.51-IIC/` | 1.51″ 透明 OLED SSD1309 | 128×64 RAM / 约 128×56 可见 |
| 0.91″ | `SpinOLED-0.91/` | 0.91″ 长条 OLED SSD1306 | 128×32 |

切换版本即进入对应目录操作，流程完全一致。

1.51 英寸透明 OLED 的切片、IIC 接线、串口控制和烧录说明见 [`SpinOLED-1.51-IIC/README.md`](SpinOLED-1.51-IIC/README.md)。

---

## 原理

显示屏是一片过中心轴的竖直平面。电机带动它绕轴旋转，转到角度 φ 时，屏上每个像素对应 3D 空间里的一个点 `(r·cosφ, r·sinφ, z)`。该点若落在模型实体内部，则点亮。一圈拆成 24 个角度，得到 24 张切片帧，电机转动时快速轮播，人眼便看到一个完整立体像。

> 每一帧是模型的**体积剖面**，不是剪影投影。单看任何一帧都不像完整物体外形，这是 POV 切片显示的固有特性，属正常现象。

---

## 软件结构

```
src/
├── main.cpp          # 固件主程序（永不改动，只读 frames.h 轮播）
└── frames.h          # 当前生效的切片数据（每换模型替换此文件）
frames_archive/        # 各模型切片归档
├── frames_monkey.h    # 猴头·正向（头顶朝上）·备用
├── frames_monkeyl.h   # 猴头·倒置（头顶朝下）← 当前实际使用（OLED 倒装）
├── frames_cube.h
└── frames_circle.h
slice_model.py         # 切片器：STL -> frames.h + 预览 PNG
make_cube.py           # 代码生成立方体 STL
make_sphere.py         # 代码生成球体 STL
```

设计原则：`main.cpp` 固定不动，每个模型只是一份不同的 `frames.h`。换模型 = 换 `frames.h` + 重新烧录。

---

## 使用方法

### 1. 准备模型

任选一种：

- **代码生成**：`python make_cube.py`（或 `make_sphere.py`），适合规则几何体
- **自备模型**：任意 `.stl` / `.obj`，需为**封闭实体**
  - 网上下载的模型多为空心外壳。可导入 Blender，用 **Voxel Remesh** 转为实心后导出
  - 也可直接在 Blender 中建模（自带基础形状均为实心），导出 STL

### 2. 切片

```bash
python slice_model.py 模型.stl out
```

依赖：`pip install trimesh numpy pillow`

输出在 `out/`：`frames.h` + 24 张 `slice_XX.png` 预览图。

> **关于切片方向**：OLED 是倒装在旋转支架上的，因此切片图是**上下倒置**的（例如猴头会头顶朝下）。这是正确的，烧录后装在支架上正好正向显示。

先看预览图确认形状无误（有黑边、各帧不同、方向倒置），再继续。

### 3. 套用切片

```bash
copy out\frames.h src\frames.h
```

（换已归档的模型时，从 `frames_archive\` 拷对应的 `.h` 覆盖 `src\frames.h` 即可。）

### 4. 编译烧录

PlatformIO -> 对应开发板 -> General -> Upload

---

## 切片参数（slice_model.py）

| 参数 | 1.51″ 透明 IIC | 0.91″ | 说明 |
|------|-------|-------|------|
| `N_SLICES` | 24 | 24 | 一圈切片数（= 固件 FRAME_COUNT） |
| `WIDTH` | 128 | 128 | 显示宽度（径向像素） |
| `HEIGHT` | 64 | 32 | 显示 RAM 高度（1.51″ 透明屏可见区约 56 行） |

> 电机控制、接线、调试相关说明见 `HANDOFF.md`。
