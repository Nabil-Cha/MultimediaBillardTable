# Linux Build & Run Guide

## Prerequisites

Install OpenCV:
```bash
sudo apt update
sudo apt install libopencv-dev cmake build-essential
```

## Configure + Build + Run (clean build)

Run from the `Main/` directory:

```bash
rm -rf build && cmake -S . -B build && cmake --build build --target opencv_app && ./build/opencv_app
```

## Build + Run (subsequent runs)

```bash
cmake --build build --target opencv_app && ./build/opencv_app
```

## Step by step

```bash
# 1. Configure
cmake -S . -B build

# 2. Build
cmake --build build --target opencv_app

# 3. Run
./build/opencv_app
```
