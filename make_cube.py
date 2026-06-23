#!/usr/bin/env python3
import trimesh
import numpy as np
from math import radians

# 横放的立方体，比例接近 128:64 = 2:1
box = trimesh.creation.box(extents=[1.2, 0.4, 0.6])  # 宽x深x高

# 整体缩小，别撑满屏幕
box.apply_scale(0.5)

box.export("cube.stl")
print("已生成 cube.stl")
print("  封闭实心:", box.is_watertight)