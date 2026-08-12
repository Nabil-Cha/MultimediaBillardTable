# Ball Type Detection System

*Solid vs. striped classification for tracked balls.*

This module decides whether each tracked ball is **Solid** or **Striped**, based on how much white is visible on it. It only handles type. Position tracking, color naming, pockets, and cues are separate features it builds on top of.

Full code is in [`Main/`](Main/). For build commands and the full config reference, see [`Main/README.md`](Main/README.md) and [`Main/BUILD_COMMANDS.txt`](Main/BUILD_COMMANDS.txt).

---

## How it works

Striped balls show a lot of white paint; solid balls barely show any. So for each tracked ball, the system measures **white percentage**: what share of the ball's visible pixels are bright enough, on all three color channels, to count as white.

Two balls are special cases, not measured this way:

- The **black 8-ball** is never Solid or Striped (type stays Unknown).
- The **cue ball** (all white) is reclassified as color White instead of getting a Solid/Striped type.

Steps run whenever a ball needs a type update:

1. Sample the pixels inside the ball's circle and count how many are bright enough on all channels to count as white.
2. Turn that count into a percentage of the ball's total visible pixels.
3. If the percentage clears the stripe threshold, mark the ball Striped; otherwise Solid.
4. If two tracked balls share the same color (a real solid/stripe pair), the whiter one is set Striped and the other Solid, overriding step 3 for that pair.
5. Whichever ball's white percentage clears the (higher) cue-ball threshold becomes the cue ball; any ball that held that role but drops below it reverts to its last known color.

## Main components

| Component | Files | Purpose |
|---|---|---|
| **Type tracking** | `type_tracking.h`, `type_tracking.cpp` | Core module. Measures white coverage per ball, applies Solid/Striped thresholds, resolves same-color pairs, and identifies the cue ball. |
| **Color tracking** (dependency) | `color_tracking.h`, `color_tracking.cpp` | Supplies each ball's color, used to skip the black ball, pair same-colored balls, and restore a demoted cue ball's last color. Also normalizes lighting on the frame before sampling. |
| **Ball tracking** (dependency) | `ball_tracking.h`, `ball_tracking.cpp` | Supplies the list of tracked balls (position + radius) that type detection samples. |
| **Config** | `config.h` | Thresholds and toggles for type detection. |

## Processing pipeline

For every tracked ball, each frame:

1. Skip the ball if `SKIP_TYPE_IF_STATIC` is on and it hasn't moved or isn't new.
2. Skip the ball if its color is Black (type stays Unknown).
3. Sample a small region around the ball and count pixels inside its circle above the brightness threshold on all three channels.
4. Compute white percentage: white pixels / total pixels in the circle.
5. Compare that percentage to the stripe threshold to set Solid or Striped.

After all balls are sampled this frame:

6. Pair up balls that share a color and re-assign Solid/Striped by relative whiteness.
7. Check whether any ball's white percentage is high enough to become, or stay, the cue ball.

## Main parameters

All settings are in [`Main/include/config.h`](Main/include/config.h). The ones that matter most for type detection:

| Parameter | Meaning |
|---|---|
| `TYPE_DETECTION` | `1` enables type detection. |
| `SKIP_TYPE_IF_STATIC` | `1` only recomputes a ball's type after it moves or is newly detected, instead of every frame. |
| `STRIPED_WHITE_PERCENT_THRESHOLD` | White percentage (x0.1%, `325` = 32.5%) above which a ball is classified Striped. |
| `WHITE_BALL_WHITE_PERCENT_THRESHOLD` | White percentage (x0.1%, `763` = 76.3%) a ball must clear to be classified as the cue ball. |
| `WHITE_BALL_HYSTERESIS_MARGIN` | How far (x0.1%) the current cue ball is allowed to dip below the threshold before losing that status, so a single noisy frame doesn't flip it. |
| `WHITE_BRIGHTNESS_THRESHOLD` | Minimum brightness (0-255) a pixel must clear on all three color channels to count as white. |
| `TYPE_DUPLICATE_COLOR_RESOLVE` | `1` enables pairing same-colored balls into one Solid and one Striped by relative whiteness. |
| `ILLUMINATION_NORMALIZE` | Corrects uneven table lighting before sampling, shared with color detection. |
| `TYPE_TUNING` | Shows a live sliders window for the thresholds above. |
| `TYPE_MASK_PREVIEW` | Shows a preview window of which pixels currently count as white. |

Most of these can also be changed live with on-screen sliders and saved back to `config.h` with a keyboard shortcut. See `Main/README.md` for the full control list.

## Inputs and outputs

| | |
|---|---|
| **Input** | The tracked ball list (position + radius) from ball tracking, each ball's color (if color detection is enabled), and the current lighting-corrected camera frame. |
| **Output** | An updated type for each tracked ball. |

Each tracked ball includes:

- `type` - Solid, Striped, or Unknown (black ball, or before enough samples are taken),
- `whitePercent` - the measured white coverage used to make that call,
- possible reclassification to color White if the ball is identified as the cue ball.

This result is drawn on the preview window and used by other features (the network publisher), which are outside the scope of this document.

---

## How to use

1. In `Main/include/config.h`, set `TYPE_DETECTION` to `1` (enable `COLOR_DETECTION` too, for black-ball exclusion, pairing, and cue-ball detection).
2. Build using the commands in [`Main/BUILD_COMMANDS.txt`](Main/BUILD_COMMANDS.txt).
3. Run the built executable. A camera preview window opens automatically.
4. Open the "Type Tuning" window and adjust the white brightness and stripe thresholds under your table's lighting until Solid/Striped labels and the cue ball are classified correctly.
