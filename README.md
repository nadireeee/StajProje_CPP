# 3D Model Viewer & Section Cutter (C++ / Qt / OpenGL / Assimp)

A C++ desktop application that loads STL/OBJ models, visualizes them with OpenGL, allows point picking, generates cross-sections on X/Y/Z axes, and exports results to CSV.

This is a clean, modular, high-performance C++ rewrite of a previously existing Python tool.

##  Features

- Load STL / OBJ models (Assimp)
- Normalized & original coordinate space
- OpenGL 3D viewer (rotate, zoom, pan)
- Axis widgets and transparency control
- Ctrl + Left Click to pick a point on mesh
- Section computation (mesh-plane intersection)
- Export sections to CSV
- Clean Architecture (core / adapters / ports)

## Installation (Windows + CLion + vcpkg)

### 1. Install vcpkg
```powershell
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
bootstrap-vcpkg.bat
