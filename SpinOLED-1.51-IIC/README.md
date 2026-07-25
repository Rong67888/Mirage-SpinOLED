# SpinOLED 1.51 IIC

这是 Mirage SpinOLED 的 **1.51 英寸透明 OLED + IIC 驱动板**独立工程，包含 3D 模型切片工具、ESP32-C3 显示固件和当前使用的帧数据。

## 硬件配置

| 项目 | 配置 |
|------|------|
| 主控 | ESP32-C3 Super Mini |
| OLED | 1.51 英寸透明 OLED |
| 驱动芯片 | SSD1309 |
| 通信方式 | IIC/I2C |
| OLED RAM | 128 x 64 |
| 实际可见区域 | 约 128 x 56 |
| 显示库 | U8g2 |

> IIC 和 I2C 是同一种总线的两种常见写法。

## 接线

| OLED/IIC 驱动板 | ESP32-C3 |
|------------------|----------|
| VCC | 按驱动板规格连接供电 |
| GND | GND |
| SDA | GPIO 4 |
| SCL | GPIO 5 |

外部同步信号使用 `GPIO 10`。程序启动后会自动扫描 OLED 的 IIC 地址，再使用扫描到的地址初始化屏幕。

## 目录结构

```text
SpinOLED-1.51-IIC/
├── src/
│   ├── main.cpp       # SSD1309 显示、同步及串口控制程序
│   └── frames.h       # 当前烧录使用的 24 帧切片数据
├── slice_model.py     # STL/OBJ/PLY 体积切片工具
├── make_cube.py       # 生成测试立方体
├── make_sphere.py     # 生成测试球体
├── platformio.ini     # ESP32-C3 PlatformIO 配置
├── .gitignore
└── README.md
```

## 生成新切片

需要 Python 3。第一次使用先安装依赖：

```bash
python3 -m pip install trimesh numpy pillow rtree
```

进入本目录并运行：

```bash
python3 slice_model.py your_model.stl out
```

模型也可以是 `.obj` 或 `.ply`，并且应尽量是封闭实体。默认生成 24 帧，每帧 `128 x 64`：

- `out/frames.h`：烧录用帧数据
- `out/slice_00.png` 至 `out/slice_23.png`：预览图片

屏幕内部显存为 128 x 64，固件把画面放入约 128 x 56 的透明可见区域中。

## 替换帧数据

先检查预览图片，再替换固件中的帧文件：

```bash
cp out/frames.h src/frames.h
```

`slice_model.py` 中的 `N_SLICES`、`WIDTH`、`HEIGHT` 必须与固件和 `frames.h` 保持一致。本工程默认值为 24、128、64。

## 编译和烧录

1. 使用 VS Code 打开 `SpinOLED-1.51-IIC` 目录。
2. 安装 PlatformIO 扩展。
3. 用 USB 连接 ESP32-C3。
4. 在 PlatformIO 中运行 Build。
5. 编译成功后运行 Upload。
6. 打开波特率为 `115200` 的串口监视器查看 IIC 扫描和 OLED 初始化状态。

安装了 PlatformIO CLI 时也可以运行：

```bash
pio run
pio run --target upload
pio device monitor --baud 115200
```

## 启动自检

固件启动后会：

1. 扫描 SDA 4、SCL 5 上的 IIC 设备地址。
2. 使用 SSD1309 `128x64 NONAME2` 初始化时序启动 OLED。
3. 显示约 3 秒的 `OLED OK` 自检图案。
4. 开始播放 `src/frames.h` 中的切片帧。

如果没有找到屏幕，先检查供电、共地、SDA/SCL 是否接反，并通过串口输出确认扫描结果。

## 串口控制

| 命令 | 功能 |
|------|------|
| `?` | 查看当前运行状态 |
| `S10`、`S12` | 设置每圈显示步数 |
| `D500` | 设置额外延迟，单位为微秒 |
| `+`、`-` | 增加或减少延迟 |
| `>`、`<` | 调整播放步数和速度 |
| `0` | 重置显示相位 |

## 提交到 GitHub

在仓库根目录运行：

```bash
git add .gitignore README.md SpinOLED-1.51-IIC
git commit -m "Add 1.51 inch IIC OLED slicing and firmware project"
git push origin main
```

生成的切片预览、PlatformIO 编译缓存和系统临时文件不会被提交。

