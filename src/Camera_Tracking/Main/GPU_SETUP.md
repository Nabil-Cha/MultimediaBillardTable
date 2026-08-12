# GPU Driver Setup (YOLO backend)

Only needed for `DETECTION_MODE 1` (YOLO). Hough (`DETECTION_MODE 0`) needs only OpenCV.

| # | Component | Version | Install path |
|---|---|---|---|
| 1 | NVIDIA GPU driver | Latest | (installer default) |
| 2 | CUDA Toolkit | 12.8 | `C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.8` |
| 3 | cuDNN | 9.23 (CUDA 12.x) | `C:\Program Files\NVIDIA\CUDNN\v9.23` |
| 4 | ONNX Runtime (GPU build) | 1.26.0, `win-x64-gpu` | `C:\Program Files\ONNX\onnxruntime-win-x64-gpu-1.26.0` |

Use the default install paths above — `BUILD_COMMANDS.txt` is hardcoded to them. Different
versions/paths work too, but then update `BUILD_COMMANDS.txt` to match.

1. Install the NVIDIA driver.
2. Install CUDA Toolkit 12.8 (default path).
3. Download cuDNN 9.23 for CUDA 12.x (NVIDIA developer account required), extract to
   `C:\Program Files\NVIDIA\CUDNN\v9.23`.
4. Download the **GPU** build of ONNX Runtime 1.26.0 `win-x64` from the
   [releases page](https://github.com/microsoft/onnxruntime/releases), extract to
   `C:\Program Files\ONNX\onnxruntime-win-x64-gpu-1.26.0`.
5. Build/run via the "Windows YOLO" section of [BUILD_COMMANDS.txt](BUILD_COMMANDS.txt).

## Verify

`DISPLAY_YOLO_GPU_STATUS 1` (default) shows CUDA/CPU status in the main window;
`YOLO_CONSOLE_OUTPUT 1` (default) prints load/fallback messages on startup.

If it silently falls back to CPU, see `BUILD_COMMANDS.txt`'s "Fix missing cublasLt64_12.dll" /
"Fix missing cudnn64_9.dll" entries — both are a missing `PATH` entry, not a broken install.

## Fallback

```cpp
#define YOLO_ALLOW_CPU_FALLBACK 1   // CPU ONNX Runtime if CUDA fails to load
#define YOLO_ALLOW_HOUGH_FALLBACK 1 // Hough if the ONNX model fails to load
```

Both on by default — a broken GPU setup degrades instead of crashing.
