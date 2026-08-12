# Gameboard Documentation

The following documentation provides a breakdown of the main script files used in the pool tracking system, detailing their responsibilities and how they interact.

## gameboard.gd
This script serves as the central controller for tracking the game state during a pool game. It manages ball movements, collisions, pocketing events, and turn timing.

### Functions

- `func _ready()`  
  Initializes all components when the scene starts.

- `func _physics_process(_delta)`  
  Called every frame; logs the current game state for debugging.

- `func send_to_logger()`  
  Sends various internal states (balls, pockets, collisions) to the logging system.

- `func init_timer()`  
  Creates a 5-second one-shot timer to end turns if needed.

- `func init_walls()`  
  Finds all wall nodes and connects collision signals.

- `func init_pockets()`  
  Finds all pocket nodes and connects pocket-detection signals.

- `func init_balls()`  
  Registers all balls and connects their movement signals.

- `func init_data_receiver()`  
  Connects to external signals that provide real-time ball data.

- `func turn_start()`  
  Starts a new turn and resets tracking variables.

- `func turn_is_over()`  
  Ends the current turn and emits the `turn_over` signal.

- `func clear()`  
  Resets turn-specific variables (e.g. moving balls, wall hits).

- `func on_wall_entered(area: Area2D)`  
  Triggered when a ball hits a wall. Tracks unique wall hits.

- `func on_pocket_entered(area: Area2D)`  
  Triggered when a ball enters a pocket. Updates tracking state.

- `func on_ball_starts_moving(ball_name: String)`  
  Registers the start of a ball's movement and tracks the first hit.

- `func on_moving_data_received(is_moving: bool)`  
  Handles the game's logic based on whether balls are still moving.

- `func on_timer_timeout()`  
  Ends the turn if the timer expires and no balls are moving.

- `func get_ball_name_from_color(ball_color: String) -> String`  
  Converts a color name (e.g. `"RED_STRIPE"`) to the internal ball ID format.

- `func _on_data_receiver_balls_received(received_balls: Array)`  
  Updates ball positions using real-world tracking data.

- `func _on_referee_remove_pocketed_ball(color: String)`  
  Removes a ball from the field after it's pocketed.

- `func _on_data_receiver_cue_received(cue: Dictionary)`  
  Stores the latest valid cue data from tracking in `current_cue` (ingestion only; the aiming line is rendered separately by `CueAimingLine`, see `cueoverlay.gd`). Connected in `Main.tscn` to `DataReceiver.cue_received`.

- `func get_current_cue() -> Dictionary`  
  The only correct way to read the latest cue. Never read `current_cue` directly: the signal feeds only the scene-node Gameboard, so the autoload duplicate's `current_cue` stays empty forever — the accessor resolves the scene node at call time and works on either instance (same pattern as `are_balls_visible()`). Returns `{}` when no cue has been seen yet.

- `func are_balls_visible() / set_balls_visible(value: bool) / toggle_balls_visibility()`  
  Show or hide the projected virtual balls (see Controls below). They toggle the visibility of the `Kugeln` parent node, whose `visible` flag is the single source of truth — no separate state flag exists, because this script runs both as an autoload and as a scene node and a duplicated flag would desync.

### Controls

**Hide / show the projected virtual balls.** When the projector overlays the real table, the virtual balls sit on top of the physical ones, which is confusing and can interfere with camera detection. Operators can switch the ball layer off during a live game:

- **Keyboard:** press **H** (input action `toggle_ball_view`, defined in `project.godot`). Handled by `Gameboard._unhandled_input()`; only the scene-node instance reacts (the autoload duplicate returns early via the `field_coordinates == null` guard, otherwise each press would toggle twice and cancel out).
- **Touchscreen HUD:** the **"Hide balls" / "Show balls"** button in the footer of every game-mode HelperScreen (Eight-Ball/Rotation, Nine-Ball, Cutthroat, One Pocket). The label reflects the current state and also follows keyboard toggles (via the `Kugeln` node's `visibility_changed` signal).

Notes:

- Only the ball layer is hidden. The table, walls, pockets, the `HeadString` line and the cue aiming line (`CueAimingLine`, see `cueoverlay.gd`) stay projected.
- Hiding works by toggling the **parent** node `/root/Pool/Kugeln`, not the individual balls — `_on_data_receiver_balls_received()` rewrites each ball's `visible` flag on every tracking frame, so per-ball toggles would be overwritten immediately.
- Tracking keeps updating ball positions while hidden, so on "Show balls" the balls reappear at their current tracked positions. Game logic (Referee, Observer, scoring) is position-based and unaffected by visibility.

## datareceiver.gd

This script processes incoming tracking data (via protobuf messages) about balls and pocket events, converts them into usable dictionaries, and emits signals for other parts of the game to react to.

### Functions

- `func process_data(data : Dictionary)`  
  Processes the received dictionary data by emitting signals for ball positions (`balls_received`), pocket events (`pockets_received`), and whether balls are moving (`moving_received`). Checks data integrity before emitting.

- `func _on_mqtt_data_received(data: PackedByteArray) -> void`  
  Decodes incoming protobuf `PackedByteArray` data into a `Frame` object, extracts ball and pocket event data, converts them into dictionaries, and calls `process_data()`.

- `func balls_to_dict(frame: MyProto.Frame) -> Dictionary`  
  Converts ball data from the protobuf `Frame` into a dictionary with an array of balls, each having `ballColor`, `x`, and `y` position fields.

- `func pockets_to_dict(frame: MyProto.Frame) -> Dictionary`  
  Converts pocket event data from the protobuf `Frame` into a dictionary containing an array of pocket events, each with `ballColor` and `pocket` identifiers.

### Signals

- `signal data_received(data : Dictionary)`  
  (Declared but currently unused) Intended to emit the full raw data dictionary when received.

- `signal moving_received(moving : bool)`  
  Emitted when data indicates whether any ball is currently moving.

- `signal balls_received(balls : Dictionary)`  
  Emitted with an array of ball position data upon reception.

- `signal pockets_received(pockets : Dictionary)`  
  Emitted with an array of pocket events when pockets are detected.

- `signal cue_received(cue : Dictionary)`  
  Emitted when a frame contains a valid, detected cue: keys `back_x`/`back_y` (rear colour tape) and `front_x`/`front_y` (blue tape, nearest the tip) — camera-normalized 0–1, forwarded unmapped — plus `offset` (camera px from the front tape to the cue tip). The camera also sends `detected`, `player` (1/2) and pre-computed `tip_x`/`tip_y`, `direction_x`/`direction_y`, `angle`; the overlay recomputes tip and direction from the markers instead, because the camera's `S` swap key flips `tip_*`/`direction_*` but not `back_*`/`front_*`. (The pre-`cfc002ca` tracker called these `red_x`/`blue_x`.) Not emitted for frames without a `cue` key (simulation) or with the camera's all-zero "no cue detected" sentinel — see `docs/Tracking-to-Game-Data-Contract.md` §3. A `[CUE]` debug print (gated on `GameLogger.DEBUG`, toggle with Ctrl+D) confirms arriving values. Wired via the `Main.tscn` connection block to two consumers: `Gameboard._on_data_receiver_cue_received` (state) and `CueAimingLine` (rendering, see `cueoverlay.gd`).

---

### Constants

- `BALL_COLOR_MAP` and `BALL_COLOR_MAP_POCKET_EV`  
  Mappings from integer color codes in the protobuf to human-readable ball color strings, used for interpreting ball and pocket event colors respectively.

## cueoverlay.gd

Draws the live aiming line for the physical cue on the projected table (script on the `CueAimingLine` `Line2D` node in `Main.tscn`). Consumes `DataReceiver.cue_received`; the geometry is computed in camera-pixel space (the markers are camera-normalized 0–1 but `offset` is raw camera pixels), then mapped to table space with the identical `FieldCoordinates` lerp the balls use, so the line stays aligned with them. The node is a sibling of `Kugeln` and therefore unaffected by the ball-hide toggle.

### Functions

- `func _on_data_receiver_cue_received(cue: Dictionary)`  
  Computes the cue tip (`front marker + normalize(front − rear) × offset`, in camera pixels), maps tip and direction to table coordinates, optionally applies exponential smoothing, and updates the `Line2D` points from the tip forward.

- `func _process(_delta)`  
  Hides the line when no valid cue arrived for `cue_timeout_ms` (the signal simply stops firing when the cue is lost, so a timeout prevents a frozen ghost line).

- `func _map_to_table(norm: Vector2) -> Vector2`  
  The balls' `lerp(field_origin, field_end, value)` mapping over `FieldCoordinates`.

### Exported settings (tunable in the Inspector on `CueAimingLine`)

- `aim_length` (default `800.0`) — projected line length in table pixels.
- `line_color` (default cyan) / `line_width` (default `7.5`, like `HeadString`) — projector-contrast styling.
- `smoothing` (default `1.0` = off) — optional extra exponential smoothing; the camera already smooths the markers (α = 0.30), so lower this only if the line jitters.
- `cue_timeout_ms` (default `500`) — how long the line survives without fresh cue data.

## observer.gd
This script monitors ball positions and events during the game, tracking movement, pocketed balls, and turn progression. It emits signals to inform the [Referee](../Referee) about key events like ball movement, pocketed balls, and turn endings.

### Functions

- `func _ready() -> void`  
  Initializes the `balls` dictionary with all ball colors set to the initial position `(0, 0)`.

- `func _on_data_received(data: Array) -> void`  
  Receives new ball position data (as an array of dictionaries) and triggers the processing of this data.

- `func processData() -> void`  
  Core logic to check ball movement and update ball positions:  
  - Detects if any ball moved beyond a small tolerance threshold.  
  - Emits `first_ball` and `second_ball` signals when respective balls move for the first time in a turn.  
  - Emits `out_of_bounds` if a ball's position is `(0, 0)` but it’s not pocketed.  
  - Emits `turn_ending` signal when ball movement stops after some movement, indicating the turn ended.

- `func _on_data_receiver_pockets_received(pockets: Array) -> void`  
  Handles pocket event data:  
  - Adds newly pocketed balls to `pocketed_balls`.  
  - Emits `pocketed` and updates counts of striped and full balls pocketed.  
  - Emits `all_striped_pocketed` or `all_full_pocketed` signals when all respective balls have been pocketed.

- `func _on_start_new_turn() -> void`  
  Resets the turn tracking variables to prepare for a new turn.

### Signals

- `signal turn_ending()`  
  Emitted when a turn is detected to have ended (no ball movement after some movement).

- `signal out_of_bounds`  
  Emitted when a ball’s position is detected as out-of-bounds (at `(0,0)` but not pocketed).

- `signal all_striped_pocketed`  
  Emitted when all striped balls have been pocketed.

- `signal all_full_pocketed`  
  Emitted when all full balls have been pocketed.

- `signal first_ball(color)`  
  Emitted when the first ball moves during a turn.

- `signal second_ball(color)`  
  Emitted when the second distinct ball moves during a turn.

- `signal pocketed(color)`  
  Emitted when a ball is pocketed.

---

This script is essential for tracking the flow of the game, ensuring the game logic is synchronized with the physical ball states and pocketing events.
## mqtt.gd
This script manages the MQTT communication for the game, handling connection, subscription, and message publishing.

- **_ready()**  
  Initializes the MQTT client with a unique client ID, connects to the broker at `tcp://localhost:1883`, subscribes to the topic `"game/updates"`, and connects a signal from the `SignalBus` for displaying colors.

- **_on_mqtt_addon_received_message(topic: Variant, message: Variant) -> void**  
  Called whenever a message is received on the subscribed MQTT topic. It increments a message counter and emits a `data_received` signal carrying the received message.

- **_on_gamemanager_display_color(rgb: Array) -> void**  
  Converts the given RGB color array to a JSON string and publishes it to the MQTT topic `"game/lights"`. This is used to control external devices (e.g., lights) based on game events.
## ball.gd

This script represents a ball in the game, tracking its movement and emitting signals when it starts moving.

- **_ready()**  
  Initializes the ball’s current and old positions.

- **_physics_process(_delta)**  
  Called every physics frame to check for movement and send logging data.

- **check_movement()**  
  Checks if the ball has moved beyond the specified tolerance. If it has moved and hasn't been marked as moved this turn, it emits the `starts_moving` signal with the ball's name and marks it as moved.

- **send_to_logger()**  
  Logs the ball’s old position, current position, movement difference, and movement state for debugging purposes.
