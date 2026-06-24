#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# =============================================================
#  slice_model.py — POV 旋转显示 · 3D 模型体积切片器(无需 Blender)
#
#  读 3D 模型(.stl/.obj/.ply) → 按角度切成 N 张图 → 输出 frames.h + 预览 PNG
#
#  原理: 显示面板绕 Z 轴旋转, 在角度 φ 时, 面板上"第 col 列(→半径 r)、
#        第 row 行(→高度 z)"的像素位于 3D 点 (r·cosφ, r·sinφ, z);
#        该点在模型内部 → 这个像素亮。逐角度逐像素判定即得切片。
#
#  依赖:  pip install trimesh numpy pillow
#  用法:  python slice_model.py 你的模型.stl [输出目录]
# =============================================================
import sys, os, math
import numpy as np
import trimesh
from PIL import Image

# ---------------- 配置(按需改) ----------------
MODEL    = sys.argv[1] if len(sys.argv) > 1 else "model.stl"
OUT_DIR  = sys.argv[2] if len(sys.argv) > 2 else "out"

N_SLICES = 24         # 一圈切多少片 (= 固件里的 FRAME_COUNT)
WIDTH    = 128          # 显示宽度(径向像素) —— 换 0.96" OLED 就改成 128
HEIGHT   = 64          # 显示高度(沿轴像素) —— 换 0.96" OLED 就改成 64
SPAN_DEG = 360        # 旋转覆盖角度(面板中心装在轴上常用 360, 也可 180)
RADIAL   = "center"   # "center"=面板跨直径(-R..R); "edge"=从轴向外(0..R)
ROTATE_X = 0          # 若模型是 Y 朝上(很多 .obj/.stl), 设 -90 或 90 转成 Z 朝上
SAVE_PNG = True       # 同时存预览 PNG
# ------------------------------------------------

print(f"读取模型: {MODEL}")
mesh = trimesh.load(MODEL, force='mesh')

if ROTATE_X:
    M = trimesh.transformations.rotation_matrix(math.radians(ROTATE_X), [1, 0, 0])
    mesh.apply_transform(M)

# 居中 + 归一化到 [-1,1]
mesh.apply_translation(-mesh.bounds.mean(axis=0))
half = (mesh.bounds[1] - mesh.bounds[0]).max() / 2.0
mesh.apply_scale(1.0 / half)

if not mesh.is_watertight:
    print("  ⚠ 模型不是封闭实体, 尝试补洞(结果可能略有瑕疵)...")
    mesh.fill_holes()

R = float(np.abs(mesh.bounds[:, :2]).max())          # 最大径向范围(x,y)
zmin, zmax = float(mesh.bounds[0, 2]), float(mesh.bounds[1, 2])

rs = np.linspace(-R, R, WIDTH) if RADIAL == "center" else np.linspace(0, R, WIDTH)
zs = np.linspace(zmin, zmax, HEIGHT)                 # row 0 = 底部(OLED 倒装, 图像上下翻)
angles = np.deg2rad(np.linspace(0, SPAN_DEG, N_SLICES, endpoint=False))

os.makedirs(OUT_DIR, exist_ok=True)
frames = []
rr, zz = np.meshgrid(rs, zs)                          # (H, W)

for i, phi in enumerate(angles):
    xs = (rr * math.cos(phi)).ravel()
    ys = (rr * math.sin(phi)).ravel()
    pts = np.column_stack([xs, ys, zz.ravel()])
    grid = mesh.contains(pts).reshape(HEIGHT, WIDTH).astype(np.uint8)
    frames.append(grid)
    if SAVE_PNG:
        Image.fromarray(grid * 255, 'L').save(os.path.join(OUT_DIR, f"slice_{i:02d}.png"))
    print(f"  片 {i:02d}/{N_SLICES}  亮点 {int(grid.sum())}")

hpath = os.path.join(OUT_DIR, "frames.h")
with open(hpath, "w", encoding="utf-8") as f:
    f.write("#ifndef FRAMES_H\n#define FRAMES_H\n#include <stdint.h>\n\n")
    f.write(f"#define FRAME_COUNT {N_SLICES}\n\n")
    f.write(f"const uint8_t frames[FRAME_COUNT][{HEIGHT}][{WIDTH}] = {{\n")
    for grid in frames:
        f.write("{\n")
        for row in grid:
            f.write("{" + ",".join(str(int(v)) for v in row) + "},\n")
        f.write("},\n")
    f.write("};\n\n#endif\n")

print(f"\n[OK] {N_SLICES} 帧 -> {hpath}  (+ 预览 PNG 在 {OUT_DIR}/)")
