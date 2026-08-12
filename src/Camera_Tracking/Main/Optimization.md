# Optimization Notes

## Detection timing

`DETECT_EVERY_N_FRAMES` controls detector spacing.

```text
1 = detect every frame
2 = detect every second frame
3 = detect every third frame
```

The value must be at least `1`. Invalid compile-time values are rejected during build.

## YOLO sync and async

```cpp
#define YOLO_ASYNC_DETECTION 0
```

YOLO runs on the current frame. The detector result is synchronized with that frame, but the frame loop waits for inference.

```cpp
#define YOLO_ASYNC_DETECTION 1
```

YOLO runs on a copied frame in the background. Display can continue while inference runs, but the result can arrive later than the current display frame.

## Between-detection tracking

```cpp
#define TRACKING_BETWEEN_DETECTIONS_MODE 0
```

Tracked balls hold their last detector position until the next detector refresh.

```cpp
#define TRACKING_BETWEEN_DETECTIONS_MODE 1
```

Confirmed balls use a small velocity estimate to predict position between detector refreshes. Prediction is capped, damped, and stopped when the predicted point leaves the table mask.

Prediction is only useful when a detector gap exists, such as `DETECT_EVERY_N_FRAMES > 1` or async YOLO.

## Detector-frame consistency

Ball coordinates, color/type classification, and ghost-cleanup ROI checks use the same detector source frame. This applies to Hough, sync YOLO, and async YOLO.

This avoids mixing old coordinates with a newer camera frame.

## Wiggle control

`WigglePx` is the live deadzone for tiny locked-ball center movements. Lower values make circles more responsive. Higher values reduce 1–2 pixel jitter.

```cpp
#define TRACKING_CENTER_UPDATE_MODE 0
```

Tiny center shifts are controlled directly by `WigglePx`.

```cpp
#define TRACKING_CENTER_UPDATE_MODE 1
```

Tiny center shifts are also gated by detector-frame ROI change.

## Ghost cleanup

When a detector refresh happens, old unmatched balls are checked against the previous detector frame. If the old ball area changed and the detector no longer matches it, the stale slot is removed instead of being kept as a ghost.

If the old area did not change, normal lost-ball grace logic can keep the ball briefly to handle detector flicker.

## Hough mode

Hough mode can run every frame or every Nth frame. Between skipped detector frames, tracked balls are kept instead of being erased immediately, which prevents flicker.

Downscaled Hough can be enabled to reduce CPU cost:

```cpp
#define USE_DOWNSCALED_HOUGH 1
```

When enabled, Hough detection runs on a smaller frame and maps detected circle coordinates back to the full camera frame. This usually improves Hough FPS, especially at high camera resolutions, but very small balls may become less precise if the downscale factor is too aggressive.

When disabled:

```cpp
#define USE_DOWNSCALED_HOUGH 0
```

Hough detection runs on the full frame. This is more direct and can be more precise, but it costs more CPU time.

The table mask is scaled consistently for the active Hough frame size, so outside-table Hough candidates are still rejected in both full-frame and downscaled Hough modes.

## Main cost areas

```text
ONNX inference
YOLO input resize/preprocess
camera frame copy for async YOLO
Hough circle detection, especially full-frame Hough
overlay drawing
color/type ROI sampling
```

Hough mode avoids ONNX Runtime cost. Downscaled Hough reduces CPU cost further. YOLO mode usually has stronger detection but depends on ONNX Runtime and the selected execution provider.
