#!/usr/bin/env python3
# make_sphere.py — 生成一个实心封闭的球 STL(不用建模)
# 依赖: pip install trimesh
# 用法: python3 make_sphere.py     -> 在当前文件夹生成 sphere.stl
import trimesh

sphere = trimesh.creation.icosphere(subdivisions=4, radius=1.0)  # 实心、封闭
sphere.export("sphere.stl")
print("已生成 sphere.stl")
print("  顶点:", len(sphere.vertices), " 面:", len(sphere.faces), " 封闭实心:", sphere.is_watertight)
