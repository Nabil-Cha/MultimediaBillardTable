# Ball Position Detection System

*Overhead-camera ball tracking for the pool table.*

This module uses an overhead camera to find where every ball is on the table, frame by frame. It only handles position. Color, type, pockets, and cues are separate features built on top of this one.

Full code is in [`Main/`](Main/). For build commands and the full config reference, see [`Main/README.md`](Main/README.md) and [`Main/BUILD_COMMANDS.txt`](Main/BUILD_COMMANDS.txt).

---

## How it works

The main detector is **YOLO**, an AI model trained on pictures of this table's balls. It looks at a frame and outputs a position and size for each ball it recognizes. This works better than plain shape detection when there's glare, shadows, or a ball is partly blocked.

A simpler backup detector, **Hough circle detection**, is also included. It looks for round shapes using basic image processing, no AI model needed. It's used as a fallback or for testing without a GPU.

Steps run every frame:

1. YOLO scans the frame and finds ball candidates (position + size).
2. Candidates outside the table area are dropped.
3. Each candidate is matched to an existing tracked ball if it's close to that ball's last position. Otherwise it becomes a new tracked ball.
4. If the detector didn't run this frame, each ball keeps its last known position (or is moved slightly based on its recent direction).

## Main components

| Component | Files | Purpose |
|---|---|---|
| **YOLO detector** | `yolo_detector.h`, `yolo_detector.cpp`, model `train-2.onnx` | Main detector. Neural network trained to recognize pool balls, loaded from the `train-2.onnx` model file. Runs on GPU, falls back to CPU. |
| **Hough detector** | part of `ball_tracking.cpp` | Backup detector. Finds circles using classic image processing, no model file needed. Less reliable under uneven lighting or clutter. |
| **Table mask** | `table_mask.h`, `table_mask.cpp` | Defines the table area as a shape in camera coordinates. Both detectors use it to reject candidates outside the table. |
| **Ball tracking** | `ball_tracking.h`, `ball_tracking.cpp` | Keeps the list of tracked balls. Matches new detections to existing balls, adds new balls, removes balls missing too long, and holds a ball's position if it's briefly covered. |
| **Config** | `config.h` | Settings file that selects the detector and controls detection/tracking behavior. |
| **Display / setup / input controls** | `display.h`/`.cpp`, `setup.h`/`.cpp`, `input_controls.h`/`.cpp` | Draws the preview window, sets up the camera, and reads keyboard shortcuts. |

## Processing pipeline

For every camera frame:

1. Read a frame from the camera.
2. Check if a re-scan is needed: something moved near a tracked ball, a ball is missing, or it's time for a routine refresh.
3. If needed, run the selected detector (YOLO or Hough) to get ball candidates.
4. Drop candidates outside the table area.
5. Match candidates to tracked balls by closest position. Unmatched candidates become new tracked balls.
6. If no re-scan happened, hold or predict each ball's position instead.
7. Draw ball positions on the preview window.

Re-scanning is skipped when not needed, to keep this fast enough for real time.

## Main parameters

All settings are in [`Main/include/config.h`](Main/include/config.h). The ones that matter most for position detection:

| Parameter | Meaning |
|---|---|
| `DETECTION_MODE` | `0` = Hough, `1` = YOLO. |
| `MAX_BALL_NUMBER` | Max balls tracked at once (16 by default: 15 object balls + cue ball). |
| `CAMERA_WIDTH`, `CAMERA_HEIGHT`, `FPS` | Requested camera resolution and frame rate. |
| `DETECT_EVERY_N_FRAMES` | Limits how often the detector can run (`2` = at most every other frame). It still only runs when something calls for it, like motion or a missing ball. |
| `TABLE_MASK_X1..X4`, `Y1..Y4` | The four corners of the table in the camera image. |
| Hough: `MIN_RADIUS`/`MAX_RADIUS`, `MIN_DIST`, `EDGE`/`ACCUM`, `ALPHA`/`BETA` | Expected ball size, minimum spacing between balls, detection strictness, contrast/brightness. |
| YOLO: `YOLO_MODEL_PATH`, `YOLO_CONFIDENCE_PERCENT`, `USE_ONNXRUNTIME_CUDA` | Model file, minimum confidence to accept a detection, use GPU if available. |
| `OCCLUSION_PROTECTION` | `1` keeps a briefly covered ball's position instead of dropping it. |

Most of these can also be changed live with on-screen sliders and saved back to `config.h` with a keyboard shortcut. See `Main/README.md` for the full control list.

## Inputs and outputs

| | |
|---|---|
| **Input** | A live video stream from a camera above the table (OpenCV `VideoCapture`). |
| **Output** | A list of tracked balls, updated every frame. |

Each tracked ball includes:

- a stable ID/slot, so the same ball keeps the same identity across frames,
- a center position (`x`, `y`) and radius in camera pixel coordinates,
- whether it's currently detected or being held/predicted.

This list is drawn on the preview window and used by other features (color/type classification, pocket detection, the network publisher), which are outside the scope of this document.

---

## How to use

1. In `Main/include/config.h`, set `DETECTION_MODE` to `0` (Hough) or `1` (YOLO), and adjust `CAMERA_WIDTH`/`CAMERA_HEIGHT`/`MAX_BALL_NUMBER` as needed.
2. Build using the commands in [`Main/BUILD_COMMANDS.txt`](Main/BUILD_COMMANDS.txt) (separate steps for Hough vs. YOLO, Windows vs. Linux).
3. Run the built executable. A camera preview window opens automatically.
4. Use the on-screen sliders and keyboard shortcuts (listed in `Main/README.md`) to calibrate the table mask and detection thresholds until tracked ball outlines line up with the real balls.
