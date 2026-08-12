extends Line2D
# Live aiming line for the physical cue (TICKET-C). Fed by DataReceiver.cue_received
# via the Main.tscn connection (scene-node path). Sibling of Kugeln, so the
# ball-hide toggle (H / "Hide balls") never affects it.

# Markers arrive normalised by the camera resolution, but `offset` is raw camera
# pixels - the tip must be computed in pixel space or the offset would distort
# anisotropically (see docs/Tracking-to-Game-Data-Contract.md §3).
const CAMERA_RESOLUTION = Vector2(1920.0, 1080.0)
const MIN_MARKER_DISTANCE_PX = 1.0  # degenerate frame guard (red == blue)

@export var aim_length : float = 800.0  # table px; the camera's own overlay projects 800
@export var line_color : Color = Color(0, 1, 1)  # Player 1 (red/blue cue): cyan, distinct from the white HeadString
@export var player2_color : Color = Color(0.2, 1.0, 0.2)  # Player 2 (green/blue cue): green. Tinted per cue["player"].
@export var line_width : float = 7.5  # matches HeadString
@export_range(0.05, 1.0) var smoothing : float = 1.0  # 1.0 = off; camera already smooths (alpha 0.30)
@export var cue_timeout_ms : int = 500  # hide when no valid cue arrived for this long
# The data contract says the colour tape is the rear marker and BLUE is the front
# (nearest the tip). Verified against the rig 2026-07-09: on both cues the blue
# tape sits at the tip, so no swap is needed. This was `true` because the tracker
# swap of 2026-07-04 predates the ball_cue_tracking tracker (cfc002ca), which
# renamed red_x/blue_x to back_*/front_* and fixed the ordering at the source.
# Only tick this if a cue is ever re-taped with the colour tape at the tip.
@export var swap_markers : bool = false

@onready var field_coordinates = get_node("/root/Pool/Helpers/FieldCoordinates")

var _last_cue_ms : int = -1
var _tip : Vector2
var _dir : Vector2

func _ready() -> void:
	visible = false
	default_color = line_color
	width = line_width

func _on_data_receiver_cue_received(cue: Dictionary) -> void:
	# Geometry in camera-pixel space, then normalise, then the same lerp mapping
	# the balls use (Gameboard._on_data_receiver_balls_received) so the line
	# stays aligned with them.
	var rear_px = Vector2(cue["back_x"], cue["back_y"]) * CAMERA_RESOLUTION
	var front_px = Vector2(cue["front_x"], cue["front_y"]) * CAMERA_RESOLUTION
	if swap_markers:
		var tmp = rear_px
		rear_px = front_px
		front_px = tmp
	var dir_px = front_px - rear_px
	if dir_px.length() < MIN_MARKER_DISTANCE_PX:
		return  # markers overlap; keep the last line until the timeout hides it
	var tip_px = front_px + dir_px.normalized() * float(cue["offset"])
	var tip_table = _map_to_table(tip_px / CAMERA_RESOLUTION)
	var front_table = _map_to_table(front_px / CAMERA_RESOLUTION)
	var rear_table = _map_to_table(rear_px / CAMERA_RESOLUTION)
	# Derive the direction from the two markers, not from (tip - front): the camera's
	# "Tip Offset" slider ranges 0..300, and at 0 the tip coincides with the front
	# marker, which would collapse that difference to a zero vector.
	var dir_table = (front_table - rear_table).normalized()

	if smoothing < 1.0 and visible:
		_tip = _tip.lerp(tip_table, smoothing)
		_dir = _dir.lerp(dir_table, smoothing).normalized()
	else:
		_tip = tip_table
		_dir = dir_table
	points = PackedVector2Array([_tip, _tip + _dir * aim_length])
	# Turn-based two-cue setup: tint the single line by which player's cue is active.
	default_color = player2_color if int(cue.get("player", 0)) == 2 else line_color
	visible = true
	_last_cue_ms = Time.get_ticks_msec()

func _process(_delta: float) -> void:
	# cue_received simply stops firing when the cue is gone (all-zero sentinel /
	# missing key are filtered in DataReceiver) - hide on timeout, no ghost line.
	if visible and Time.get_ticks_msec() - _last_cue_ms > cue_timeout_ms:
		visible = false

# Identical mapping to the balls' positioning so the line aligns with them.
func _map_to_table(norm: Vector2) -> Vector2:
	var field_origin = field_coordinates.global_position
	var field_end = field_origin + field_coordinates.size
	return Vector2(lerp(field_origin.x, field_end.x, norm.x),
		lerp(field_origin.y, field_end.y, norm.y))
