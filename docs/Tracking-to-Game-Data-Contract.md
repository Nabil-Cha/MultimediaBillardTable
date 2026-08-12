# Tracking → Game Data Contract (Handover)

**Scope:** the data sent from the tracking system (`src/tracking_2/Camera_Tracking`) to
the game (`src/Game_2.0`), how it is transported, in what format, and at what frequency.

**Status:** documents the **as-is** wire reality, verified from source on **2026-06-17**.
⚠️ The two ends **do not currently interoperate** — the camera sends JSON, the game parses
Protobuf. The "Known mismatches" section lists every gap that must be closed for the
pipeline to work end-to-end.

---

## 1. Transport & topology

```
tracking_2 (camera, C++)            bridge (udp_to_mqtt.py)             Game_2.0 (Godot)
  TrackingPublisher  --UDP datagram-->  binds UDP, republishes  --MQTT-->  mqtt.gd subscribes
  127.0.0.1:5005       (JSON bytes)      to MQTT topic "tracking"  (QoS 0)  topic "tracking"
                                                                            DataReceiver parses

  (test stand-in: src/Simulation/DataSender.gd also sends to UDP :5005)
```

| Hop | Protocol | Address / topic | Notes |
|-----|----------|-----------------|-------|
| Camera → Bridge | UDP datagram | `127.0.0.1:5005` | Hardcoded in `tracking_publisher.cpp` (`PUBLISHER_IP` / `PUBLISHER_PORT`). UDP = fire-and-forget, no delivery guarantee. |
| Bridge → Broker | MQTT publish | broker `:1883`, topic `tracking`, QoS 0 | `udp_to_mqtt.py` forwards the **raw payload bytes unchanged** (format-agnostic). Broker host via env `MQTT_BROKER` (default `localhost`; `mosquitto` under Docker). |
| Broker → Game | MQTT subscribe | `tcp://localhost:1883`, topic `tracking`, QoS 0 | `Game_2.0/Gameboard/mqtt.gd`. |
| Game → LEDs (return path) | MQTT publish | topic `game/lights`, `[R,G,B]` JSON | Consumed by `src/Hardware/LedServer.py` on the Pi; strip is driven as **GRB** (R/G swapped on the Pi). Out of scope for tracking, listed for completeness. |

**Why a bridge exists:** sending MQTT directly from Godot is capped at ~6 fps (known
limitation). UDP → bridge → MQTT avoids that ceiling. The bridge is a single point of
failure and does no validation — it forwards whatever bytes arrive.

---

## 2. Frequency

- **Camera:** one message **per processed frame**, every loop iteration where the publisher
  is ready (`main.cpp`, guarded by `TRACKING_PUBLISHER`). Camera is configured for
  `FPS 30` at `1920×1080` (`config.h`); the real rate is bounded by YOLO/processing speed.
- **Bridge:** forwards immediately per UDP datagram received; no batching, no throttling.
- A message is sent **every frame regardless of movement** — the `moving` flag (below)
  tells the game whether anything changed, rather than gating transmission.

---

## 3. Format A — what the camera ACTUALLY sends (JSON, current)

Built by `TrackingPublisher::buildJson` (`tracking_publisher.cpp`). One UDP datagram =
one JSON object (text, UTF-8):

```json
{
  "moving": false,
  "balls": [
    {
      "ballColor": "Yellow",
      "ballType":  "Solid",
      "ballLabel": "Yellow Solid",
      "x": 0.512300,
      "y": 0.337800
    }
  ],
  "pocketEvents": [
    { "ballColor": "Yellow Solid", "pocket": 3 }
  ],
  "cue": {
    "red_x": 0.410000,
    "red_y": 0.620000,
    "blue_x": 0.550000,
    "blue_y": 0.700000,
    "offset": 29.000000
  }
}
```

| Field | Type | Range / values | Meaning |
|-------|------|----------------|---------|
| `moving` | bool | — | `anyFrameChanged`: did any tracked ball move/change this frame. |
| `balls[]` | array | — | All balls detected this frame (order arbitrary, not identified across frames). |
| `balls[].ballColor` | string | `Yellow` `Blue` `Red` `Purple` `Orange` `Green` `Maroon` `Black` `White` `Unknown` | **Title-case.** From `ballColorToString` (`color_tracking.cpp`). |
| `balls[].ballType` | string | `Solid` `Striped` `Unknown` | Solid/striped, **separate** from color. From `ballTypeToString`. |
| `balls[].ballLabel` | string | e.g. `"Yellow Solid"`, `"Unknown"` | Human label = color + " " + type (`getBallLabel`). |
| `balls[].x` | number | `0.0 … 1.0` | Normalized = `pixelX / 1920`. 6 decimals. |
| `balls[].y` | number | `0.0 … 1.0` | Normalized = `pixelY / 1080`. 6 decimals. |
| `pocketEvents[]` | array | — | Pocketing events this frame. |
| `pocketEvents[].ballColor` | string | e.g. `"Yellow Solid"` | ⚠️ This carries the **label** (color + type), not a bare color token. |
| `pocketEvents[].pocket` | int | `0 … 5` | **Canonical numbering** (`config.h`, and identical to the simulation physics `main.gd get_potted_hole`): `0`=top-right, `1`=top-mid, `2`=top-left, `3`=bottom-right, `4`=bottom-mid, `5`=bottom-left. Consumed by game logic since One Pocket (2026-07-02). |
| `cue` | object | — | Cue-stick markers, **always present** in camera frames (added to contract 2026-07-03; built unconditionally by `buildJson`, even when compiled with `CUE_DETECTION` off). |
| `cue.red_x` / `cue.red_y` | number | `0.0 … 1.0` | Rear tape marker, normalized = `pixel / 1920` resp. `/ 1080`. |
| `cue.blue_x` / `cue.blue_y` | number | `0.0 … 1.0` | Front tape marker (toward the tip), same normalization. |
| `cue.offset` | number | px | Distance from the front tape to the physical cue tip. Constant `29.0` in the current tracker, sent even when no cue is detected. |

**"No cue detected" convention (agreed 2026-07-03):**
- The **camera** never omits the key; it signals "no cue" by sending **all four tape coordinates as `0.0`** (`offset` stays `29.0`) — see `main.cpp` (`CueData` defaults) / `tracking_publisher.h`.
- The **simulation** (`Simulation/scenes/DataSender.gd`) omits the `cue` key entirely.
- The **game** treats both as normal: `DataReceiver.process_data()` emits `cue_received(cue)` **only** when the key is present, all five fields are numeric, and the tape coordinates are not all zero (`_is_valid_cue`). Missing/zero/malformed cues produce no signal and no warning, so downstream consumers never see stale or sentinel data. Values are forwarded unmapped (still camera-normalized 0–1).

---

## 4. Format B — what the game CURRENTLY expects (Protobuf)

Defined in `src/tracking_processing.proto`; decoded by `Game_2.0/Gameboard/DataReceiver.gd`
(`Frame.from_bytes`). Binary, not text.

```
Frame {
  repeated ProtoBall  balls        = 1;
  repeated PocketEvent pocketEvents = 2;
}
ProtoBall   { double x; double y; BallColor ballColor; }   // x,y normalized 0.0..1.0
PocketEvent { Pocket pocket; BallColor ballColor; }
```

`BallColor` enum (integer on the wire):

| # | Name | # | Name |
|---|------|---|------|
| 0 | UNKNOWN | 9 | FULL_ORANGE |
| 1 | BLACK | 10 | STRIPED_YELLOW |
| 2 | WHITE | 11 | STRIPED_BLUE |
| 3 | FULL_YELLOW | 12 | STRIPED_RED |
| 4 | FULL_BLUE | 13 | STRIPED_PURPLE |
| 5 | FULL_RED | 14 | STRIPED_BROWN |
| 6 | FULL_PURPLE | 15 | STRIPED_GREEN |
| 7 | FULL_BROWN | 16 | STRIPED_ORANGE |
| 8 | FULL_GREEN | | |

`Pocket` enum: `TOP_LEFT=0, TOP_MID=1, TOP_RIGHT=2, BOTTOM_LEFT=3, BOTTOM_MID=4, BOTTOM_RIGHT=5`.
⚠️ This enum ordering (and the matching old `DataSender.POCKET_NAME_MAP` debug labels) is where
the earlier "mirrored pocket numbering" claim came from — it never described the wire. The actual
indices emitted by both senders agree (see §3 and mismatch #4 below).

**No `moving`, no `ballType`, no `ballLabel` fields exist in this format.**

After decoding, `DataReceiver` maps the enum int → the game's internal **string**
vocabulary (`BALL_COLOR_MAP`), which is what the rest of the game uses:

`WHITE, YELLOW, BLUE, RED, PURPLE, ORANGE, GREEN, MAROON, BLACK,`
`YELLOW_STRIPE, BLUE_STRIPE, RED_STRIPE, PURPLE_STRIPE, MAROON_STRIPE, GREEN_STRIPE, ORANGE_STRIPE`

(Note `FULL_BROWN`/`STRIPED_BROWN` in the proto map to `MAROON`/`MAROON_STRIPE` in the game.)

---

## 5. Known mismatches (status as of 2026-07-02)

| # | Topic | Camera (Format A) | Game (Format B) | Status |
|---|-------|-------------------|-----------------|--------|
| 1 | **Encoding** | JSON text | ~~Protobuf binary~~ | ✅ **Resolved** — `DataReceiver._on_mqtt_data_received` parses the JSON directly; the Protobuf path is dead code. |
| 2 | **Color value** | string `"Yellow"` (Title-case) | game token `YELLOW` (UPPERCASE) | ✅ **Resolved** — normalized in `DataReceiver.process_data` (balls array). |
| 3 | **Stripe encoding** | separate `ballType` field | baked into one value (`*_STRIPE`) | ✅ **Resolved** — `"Yellow"`+`"Striped"` folded to `YELLOW_STRIPE` in `DataReceiver.process_data` (balls array). |
| 4 | **Pocket numbering** | `0`=top-right … `5`=bottom-left | same (see status) | ✅ **Resolved 2026-07-02** — the "mirror" was label-only: the sim physics (`get_potted_hole`) emits the **same** indices as the camera; only the dead Protobuf `Pocket` enum (§4) and `DataSender.POCKET_NAME_MAP` debug labels said otherwise (labels fixed). Canonical numbering: `0`=TR, `1`=TM, `2`=TL, `3`=BR, `4`=BM, `5`=BL. First consumer: One Pocket (`OnePocketRuleHandler.TARGET_POCKETS`). Still to do once on the real table: drop a ball top-right, confirm `pocket=0`. |
| 5 | **Pocket event color** | label `"Yellow Solid"` | bare color token e.g. `YELLOW` / `YELLOW_STRIPE` | ✅ **Resolved 2026-07-02** — `DataReceiver.normalize_pocket_color()` folds camera labels into game vocabulary (`"White Striped"` → `WHITE`, unknown labels → `UNKNOWN`); simulation strings pass through unchanged (fast path). |
| 6 | **`moving` flag** | provided | parsed, but sim always sends `false` | `Observer`'s position-delta detection drives turns for both senders; the `moving`-flag path in `Gameboard` is a redundant secondary trigger. |
| 7 | **Extra fields** | `ballType`, `ballLabel` | `ballType` consumed for stripe folding; `ballLabel` ignored | Informational only. |

---

## 6. Recommendation (for the "agreed fields" decision)

The camera already emits JSON and the camera code is owned by the tracking team. The
lowest-friction agreement is: **standardize on the camera's JSON** and update
`Game_2.0/DataReceiver.gd` (and `src/Simulation/DataSender.gd`, for test parity) to parse
it — translating colors to the game vocabulary, combining `ballColor`+`ballType` into the
`*_STRIPE` tokens, re-indexing pockets, and deriving a bare color for pocket events.
This is what branch `integration-test-v2` did before it was reverted; doing it
deliberately (with the mappings above pinned down) closes mismatches #1–#6.

Open items to confirm **with the tracking team**:
- Is the JSON schema in §3 stable / frozen?
- Agree the canonical pocket numbering (pick one; document the mapping).
- Should pocket events carry a bare color + type instead of the combined label?
- Confirm `moving` semantics (any-ball-changed vs. all-balls-settled).

---

## 7. Foul adjudication data and game signal

The live JSON and the legacy Protobuf payload both provide enough data to
identify a **scratch**: a `pocketEvents[]` entry whose normalized `ballColor` is
`WHITE`. Ball positions also let `Gameboard/observer.gd` infer a candidate for
the first object ball that moved, which is used for wrong/lowest-ball-first
checks. If motion blur hides the whole flight and only an object-ball pocket
event survives, `Referee.gd` uses that potted object as a last-resort contact
candidate so a valid tracked pot is not reported as `NO_OBJECT_BALL_CONTACT`.
These are heuristics, not a measured collision sequence; a fast or occluded
ball can still make the true first-contact order inconclusive.

When a tracked stroke ends without any object-contact candidate,
`Referee.gd` emits `FOUL:NO_OBJECT_BALL_CONTACT` and grants the incoming player
ball-in-hand. This applies on the opening break as well as later turns. A
cue-ball pocket event independently produces `FOUL:CUE_BALL_POCKETED` and also
grants ball-in-hand, regardless of whether player groups have been assigned.

For Eight Ball, a confirmed own-group pocket takes precedence when that
movement heuristic claims a different ball moved first. This prevents a valid
physical-table pot from becoming a false `WRONG_BALL_FIRST` foul. A dry shot
still uses the movement candidate. The unavoidable trade-off is that a true
wrong-first combo followed by an own-group pot cannot be proven until tracking
adds an explicit first-contact field.

Neither payload contains rail/cushion-contact events, and the game does not
derive them reliably from the sparse tracked positions. Consequently,
**no-rail-contact fouls cannot currently be adjudicated by the live tracking
pipeline**. Tracking must add a per-shot rail-contact fact (and preferably an
explicit first-contact fact) before those rules can be enforced without false
fouls.

At turn adjudication `Referee.gd` separates foul mismatches from ordinary
end-of-inning mismatches. A foul calls `Gamemanager.foul()` and emits exactly
one structured event:

```gdscript
SignalBus.foul_committed.emit({
    "reason": String,       # existing FOUL:* code/message
    "flag": String,         # ruleset flag that failed
    "offender": String,     # shooter whose turn ended
    "beneficiary": String,  # opponent now active
    "ruleset": String,
    "ball_in_hand": bool,   # false for a terminal illegal-black outcome
})
```

`Referee.last_foul` retains the same snapshot for state-based consumers.
`rule_message(message)` remains in place for existing LED/text feedback. The
Helper Screen consumes `foul_committed(foul)` when `ball_in_hand` is true,
prompts the beneficiary to place the physical cue ball, and then emits:

```gdscript
SignalBus.ball_in_hand_confirmed.emit(beneficiary)
```

Referee accepts that confirmation only while placement is pending and only
when `beneficiary` is still the active player. Until then it does not emit
`start_new_turn`, leaving Observer in its handover state so cue-ball placement
cannot be mistaken for a shot. The confirmation is manual; the tracking
payload does not validate the placement location or stationary state.
