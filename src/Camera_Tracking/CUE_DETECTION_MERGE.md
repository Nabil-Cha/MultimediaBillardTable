# Cue Detection — Merge Guide

The cue stick detector (`CueDetector`) was a standalone program (`main_cue.cpp`) that ran
separately from the ball tracking pipeline. It has been merged into the main app so cue
tracking and ball tracking run together in one window from a single executable.

---

## What Changed

| File | What was done |
|---|---|
| `Main/include/CueDetector.h` | Already existed — fixed include: changed `<opencv2/opencv.hpp>` → `<opencv2/core.hpp>` to avoid a macro conflict with `THRESHOLD` defined in `config.h` |
| `Main/src/CueDetector.cpp` | Already existed — added `<opencv2/imgproc.hpp>` and `<opencv2/highgui.hpp>` (needed now that the header no longer pulls them in) |
| `Main/include/config.h` | Added `#define CUE_DETECTION 1` toggle — set to `0` to compile without cue detection |
| `Main/src/main.cpp` | Instantiates `CueDetector`, calls `processFrame()` each frame, handles `[C]` and `[S]` keys |
| `Main/CMakeLists.txt` | Added `src/CueDetector.cpp` to the build |
| `Main/src/main_cue.cpp` | The old standalone entry point — **no longer needed**, kept for reference only |

---

## Keyboard Controls Added

| Key | Action |
|---|---|
| `C` | Toggle cue calibration windows (HSV sliders + tracking zone overlay) |
| `S` | Swap cue aim direction if the aim line appears reversed |

> `S` only affects cue tracking when the rack template mode is **off**. While the rack
> template is active, `S` still moves the rack down as before.

---

## Turning Cue Detection On/Off

Open `Main/include/config.h` and change line:

```cpp
#define CUE_DETECTION 1   // 1 = on, 0 = off
```

Set to `0` and rebuild — the `CueDetector` code is completely excluded from the binary.

---

## Build & Run (no changes needed)

The build command is the same as always. From the `Main/` directory:

```bash
# Clean build
rm -rf build && cmake -S . -B build && cmake --build build --target opencv_app && ./build/opencv_app

# Subsequent builds (no clean needed)
cmake --build build --target opencv_app && ./build/opencv_app
```

---

## How It Works (brief)

Each frame, after all ball tracking overlays are drawn onto `displayFrame`, the main loop
calls:

```cpp
cueDetector.processFrame(displayFrame);
```

`CueDetector` looks for **two blue HSV markers** placed ~5 cm apart on the cue stick.
It identifies the rear tape (`p1`) and the front tape (`p2`), smooths their positions
across frames using an Exponential Moving Average, and draws:

- A green line between the two markers
- A red dashed aim line extending forward from the calculated cue tip
- On-screen text showing angle and tip coordinates

When the cue is temporarily blocked, the last known position is held for up to 4 frames
before the overlay disappears.

---

## Why the Include Had to Change

`CueDetector.h` originally used `#include <opencv2/opencv.hpp>` (the full OpenCV bundle).
That bundle includes `features2d.hpp`, which contains:

```cpp
virtual void setThreshold(int threshold) = 0;
```

`config.h` defines `#define THRESHOLD 500`, so the preprocessor expanded `threshold` → `500`
inside OpenCV's class body, causing hundreds of compiler errors.

**Fix:** `CueDetector.h` now uses `#include <opencv2/core.hpp>` only (sufficient for the
header's type declarations). `CueDetector.cpp` adds `imgproc.hpp` and `highgui.hpp`
directly, which is where they are actually needed.
