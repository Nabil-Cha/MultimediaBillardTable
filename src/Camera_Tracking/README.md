# Camera Tracking

Overhead-camera pipeline: detects balls, classifies color/type, detects pockets, tracks the cue,
optionally publishes it all as JSON over UDP. This is the "Tracking Software" from the [project
README](../../README.md).

Demo video: [Camera_Tracking.mov](Camera_Tracking.mov).

## Setup order

1. Physical setup (every session): [Main/CAMERA_SETUP.md](Main/CAMERA_SETUP.md).
2. GPU driver setup (one-time, YOLO only): [Main/GPU_SETUP.md](Main/GPU_SETUP.md). Skip for Hough-only.
3. Build: [Main/BUILD_COMMANDS.txt](Main/BUILD_COMMANDS.txt) (Linux short version:
   [Main/LINUX_BUILD.md](Main/LINUX_BUILD.md)).
4. YOLO model in place: [Main/MODEL_SETUP.txt](Main/MODEL_SETUP.txt). Skip for Hough-only.
5. Set feature switches in `Main/include/config.h` (`DETECTION_MODE`, `CUE_DETECTION`,
   `COLOR_DETECTION`, `TYPE_DETECTION`, `POCKET_DETECTION`, `TRACKING_PUBLISHER`) — see
   [Main/README.md](Main/README.md).
6. Run the executable.
7. Calibrate, in order: table mask → rack template (`T`, `WASD`/`+`/`-`, `I`) → pocket zones →
   color/type tuning. Save with `U`.
8. If integrating with the game/simulation side, set `TRACKING_PUBLISHER 1` — see
   [Talking to the rest of the project](#talking-to-the-rest-of-the-project).

Full control list and config reference: [Main/README.md](Main/README.md).

## Pipeline

```text
camera frame
   -> ball detection (YOLO or Hough)         BALL_POSITION_DETECTION.md
   -> color classification                   Main/README.md (Color detection)
   -> type classification (Solid/Striped)     BALL_TYPE_DETECTION.md
   -> pocket detection                        Main/README.md (Pocket detection)
   -> cue stick tracking                      CUE_DETECTION_MERGE.md
   -> UDP JSON publisher (optional)           Main/README.md (Tracking publisher)
```

## Docs

| Doc | Covers |
|---|---|
| [Main/README.md](Main/README.md) | Config reference, controls, publisher JSON format. |
| [Main/CAMERA_SETUP.md](Main/CAMERA_SETUP.md) | Pre-session physical/anti-flicker checklist. |
| [Main/GPU_SETUP.md](Main/GPU_SETUP.md) | CUDA/cuDNN/ONNX Runtime GPU setup. |
| [Main/BUILD_COMMANDS.txt](Main/BUILD_COMMANDS.txt) | Build commands, Windows/Linux, Hough/YOLO. |
| [Main/LINUX_BUILD.md](Main/LINUX_BUILD.md) | Linux build/run quickstart. |
| [Main/MODEL_SETUP.txt](Main/MODEL_SETUP.txt) | Where `train-2.onnx` lives, how it was exported. |
| [Main/DETECTION_MODES.txt](Main/DETECTION_MODES.txt) | Detection/tracking mode switches. |
| [Main/Optimization.md](Main/Optimization.md) | Performance notes. |
| [BALL_POSITION_DETECTION.md](BALL_POSITION_DETECTION.md) | Ball position detection/tracking deep dive. |
| [BALL_TYPE_DETECTION.md](BALL_TYPE_DETECTION.md) | Solid/Striped classification deep dive. |
| [CUE_DETECTION_MERGE.md](CUE_DETECTION_MERGE.md) | Cue detection deep dive. |

No standalone deep dive yet for color or pocket detection — covered in
[Main/README.md](Main/README.md) and inline `config.h` comments.

## Talking to the rest of the project

With `TRACKING_PUBLISHER` on, one UDP/JSON datagram per frame goes to a Python bridge, which
republishes over MQTT to `Game_2.0` and the Simulation. Payload shape:
[Main/README.md](Main/README.md#tracking-publisher). Cross-team wire contract:
[docs/Tracking-to-Game-Data-Contract.md](../../docs/Tracking-to-Game-Data-Contract.md),
[docs/Integration-Data-Flow.md](../../docs/Integration-Data-Flow.md) — confirm with the
game/simulation team before changing the JSON shape.

## Layout

```text
src/Camera_Tracking/
├── README.md                    - this file
├── BALL_POSITION_DETECTION.md
├── BALL_TYPE_DETECTION.md
├── CUE_DETECTION_MERGE.md
├── Camera_Tracking.mov
└── Main/                        - buildable source code
    ├── README.md
    ├── CAMERA_SETUP.md
    ├── GPU_SETUP.md
    ├── BUILD_COMMANDS.txt
    ├── LINUX_BUILD.md
    ├── MODEL_SETUP.txt
    ├── DETECTION_MODES.txt
    ├── Optimization.md
    ├── CMakeLists.txt
    ├── train-2.onnx              - YOLO model
    ├── include/                  - headers, config.h
    └── src/                      - implementation
```
