# Billiard Ball Tracking

C++/OpenCV pipeline that detects and tracks balls (YOLO via ONNX Runtime or classic Hough), classifies
their color and type (Solid/Striped), detects pockets, tracks the cue stick, and optionally publishes
all of it as JSON over UDP for the Godot simulation.

Technical reference (config, controls, publisher format). For the full setup/run order, see the
[module README](../README.md).

## Building

YOLO backend: GPU driver setup first, [GPU_SETUP.md](GPU_SETUP.md). Skip for Hough-only.

Build commands: [BUILD_COMMANDS.txt](BUILD_COMMANDS.txt) (Windows/Linux, Hough/YOLO, DLL fixes).
Linux quickstart: [LINUX_BUILD.md](LINUX_BUILD.md). Model path: [MODEL_SETUP.txt](MODEL_SETUP.txt).

Before running in the lab: [CAMERA_SETUP.md](CAMERA_SETUP.md) (curtains, LEDs, anti-flicker,
projector background).

## Main config

Edit `include/config.h`. Every tunable is defined there with an inline comment; the values below are
the ones most likely to need changing.

```cpp
#define DETECTION_MODE 1     // 0 = Hough, 1 = YOLO
#define CUE_DETECTION 1
#define COLOR_DETECTION 1
#define TYPE_DETECTION 1
#define POCKET_DETECTION 1
#define TRACKING_PUBLISHER 0 // 1 = send UDP JSON to the Python bridge
```

See [DETECTION_MODES.txt](DETECTION_MODES.txt) and [Optimization.md](Optimization.md) for how
`DETECTION_MODE`, `YOLO_ASYNC_DETECTION`, and `TRACKING_BETWEEN_DETECTIONS_MODE` interact and what
they cost.

Pocket removal is controlled by one setting:

```cpp
#define POCKET_REMOVE_POCKETED_FROM_GAME 0
```

`0` reports pocket events but does not reduce active ball count or remove pocketed colors from the
color pool. `1` reduces active object-ball count and removes pocketed object-ball colors from the
available color pool.

Color detection permanently uses the nearest pool-color prototype method (`COLOR_PROTO_*` values,
tunable live — see Controls). The old HSV range mode was removed.

Type detection permanently uses the original BGR white-percent method. The newer HSV/ring type mode
was removed.

Cue detection is enabled by default and runs every N frames:

```cpp
#define CUE_PROCESS_EVERY_N_FRAMES 2
```

Occlusion protection (holds confirmed balls in place while a hand/cue covers them) is on by default:

```cpp
#define OCCLUSION_PROTECTION 1
```

## Controls

```text
H       = show/hide help window and print controls to console
Q       = quit
P       = enable/disable tracking
R       = reset tracked balls only
X       = full reset: tracked balls + active count + pocket state + color inventory
T       = show/hide rack template
I       = initialize rack from template
O       = show/hide pocket markers
B       = show/hide YOLO boxes (YOLO mode only)
C       = show/hide cue calibration (cue detection only)
S       = swap cue red/blue direction when rack template is hidden (cue detection only)
WASD    = move rack template
+/-     = resize rack template
L       = hide/restore all debug and tuning windows except the main "Ball Detection" window
K       = enable/disable color calibration mode
1-9     = (color calibration mode) select Yellow/Blue/Red/Purple/Orange/Green/Maroon/Black/White, then click that ball
F       = calibrate occlusion background from the current frame (occlusion + static-background mode only)
G       = save the occlusion background PNG
J       = reload the occlusion background from the saved PNG
U       = save all live-tuned slider values back into config.h (writes a .bak backup first)
```

Runtime tuning windows (table mask, pocket zones, occlusion, YOLO detection, color/type) expose their
own trackbars; changes made there are only persisted to `config.h` when you press `U`.

## Cue detection

The cue detector tracks two blue HSV tape markers on the cue stick, smooths them across frames, and
derives tip position, aim direction, and angle. See [CUE_DETECTION_MERGE.md](../CUE_DETECTION_MERGE.md)
for how it was merged into the main app and why `CueDetector.h` only includes `opencv2/core.hpp`
(`opencv2/opencv.hpp` conflicts with the `THRESHOLD` macro in `config.h`).

## Tracking publisher

When `TRACKING_PUBLISHER` is `1`, each frame is sent as UDP JSON to `127.0.0.1:5005`, where a Python
bridge (`udp_to_mqtt.py`) forwards it to the MQTT broker for the Godot simulation. Payload shape:

```json
{
  "moving": true,
  "balls": [{ "ballColor": "Yellow", "ballType": "Solid", "ballLabel": "1", "x": 0.0, "y": 0.0 }],
  "pocketEvents": [{ "ballColor": "Yellow", "pocket": 0 }],
  "cue": {
    "detected": true,
    "player": 0,
    "back_x": 0.0, "back_y": 0.0,
    "front_x": 0.0, "front_y": 0.0,
    "tip_x": 0.0, "tip_y": 0.0,
    "direction_x": 0.0, "direction_y": 0.0,
    "angle": 0.0,
    "offset": 29.0
  }
}
```

Ball and cue coordinates use the same normalization basis from `CAMERA_WIDTH` / `CAMERA_HEIGHT`.

## Notes

- Occlusion/recovery logic is included by default and can be disabled with `OCCLUSION_PROTECTION 0`.
  It preserves confirmed balls while their last known position is covered by the occlusion/noise mask,
  then relinks them by closest position once the mask clears, with a real-time failsafe timeout
  (`OCCLUSION_RECOVERY_GRACE_SECONDS`).
- Clustered-pocket cancellation is conservative: another nearby ball does not cancel a pocket
  candidate unless it is extremely close and color/type-compatible when known.
- Pocket-mouth cluster recovery (`POCKET_CLUSTER_RECOVERY`) relaxes YOLO radius/aspect/merge checks
  only for detections inside a pocket zone, so a ball partially hidden at the pocket mouth is not
  dropped as noise, without affecting detection anywhere else on the table.
- Color detection uses only the nearest pool-color prototype method.
- Type detection uses only the original BGR white-percent method.
- Cue output is included in publisher JSON when `TRACKING_PUBLISHER` is enabled.

## See also

- [../README.md](../README.md) — module overview and full run/setup order.
- [../BALL_POSITION_DETECTION.md](../BALL_POSITION_DETECTION.md) — deep dive on detection/tracking.
- [../BALL_TYPE_DETECTION.md](../BALL_TYPE_DETECTION.md) — deep dive on Solid/Striped classification.
- [../CUE_DETECTION_MERGE.md](../CUE_DETECTION_MERGE.md) — cue detection deep dive.
