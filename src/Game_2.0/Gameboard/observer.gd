extends Node

var balls: Dictionary = {}
var latest_data: Array = []
var is_first_frame: bool = true
var pocketEvent: Array = []
# Movement threshold in normalised coords, tunable in the Inspector at the
# real table. Two camera artifacts must stay below it: centroid jitter
# (sub-pixel) and classification flicker (e.g. PURPLE<->PURPLE_STRIPE redraws
# the bounding box, ping-ponging the centre by ~0.010-0.018 - measured
# 2026-07-04). 0.02 ≈ 38 px at 1920, still under one ball diameter; real shots
# in the same session displaced balls by 0.05-0.6.
@export_range(0.0001, 0.05, 0.0001) var movement_tolerance: float = 0.02

var ball_moved: bool = false
var ball_moved_this_turn: bool = false
var is_waiting_for_new_turn: bool = false
# A single quiet frame must not end the turn: the camera's colour classification
# flickers (balls drop to UNKNOWN for a frame), which removes them from the
# movement scan and fakes stillness. The table has to stay still for this long.
@export var turn_end_still_ms: int = 1000
var _still_since_ms: int = -1
# Movement is judged against a per-colour resting ANCHOR, not frame-to-frame
# diffs: the real camera loses a struck ball for its whole flight (motion blur
# -> UNKNOWN) and only re-sees it near rest, while noise can teleport a label
# for a frame. A ball has moved once it is seen away from its anchor on this
# many consecutive sightings (frames where the label is absent don't reset the
# count). Returning to the anchor resets it, so one-frame label steals and
# A<->B label flicker never confirm.
@export var movement_confirm_sightings: int = 5
var _anchor: Dictionary = {}     # colour -> resting position
var _displaced: Dictionary = {}  # colour -> consecutive sightings away from anchor
# A ball-off-table foul needs the (0,0) sentinel on this many consecutive
# sightings: a genuinely off-table ball keeps reporting (0,0) frame after
# frame (the sender derives it from the ball's actual position), while a
# camera/scaling glitch produces it for a single frame - which must not
# steal the turn with a false foul.
@export var oob_confirm_sightings: int = 3
var _oob_sightings: Dictionary = {}  # colour -> consecutive (0,0) sightings
signal turn_ending()

var pocketed_balls:= {}
signal out_of_bounds

var striped_pocketed_count: int = 0
var full_pocketed_count: int = 0
signal all_striped_pocketed
signal all_full_pocketed

signal first_ball(color)
var first_ball_moved: bool = false
var first_ball_color

signal pocketed(color)
var is_connected: bool = false

signal second_ball(color)
var second_ball_moved: bool = false
var second_ball_color

# Table-cleared detection. Independent of the rules' rack model: the match is
# over (for play-to-clear modes like Rotation) once the camera/sim reports no
# object balls on the table for a sustained debounce. Works identically for
# the simulation and a real camera, and is robust to the rack model being a
# ball off (occlusion at break, detection noise) - we read the actual table,
# not a count we guessed at rack time.
const TABLE_CLEAR_DEBOUNCE_MS := 2000
# Occlusion guard: a player leaning over the table can hide EVERY ball for
# 2+ s, which used to fire table_cleared and irreversibly resolve Rotation /
# One Pocket on the current score. A real clear is distinguishable: balls
# leave via pockets (there is a recent pocket event) and the table decays
# through a nearly-empty state first, instead of jumping from populated to
# empty in one step. Thresholds:
# - >= TABLE_CLEAR_MANY_BALLS visible counts as "populated" (a legit endgame
#   runs 2 -> 1 -> 0, occlusion of a live rack hides 3+ at once);
# - the empty run must start TABLE_CLEAR_SETTLE_MS after the table was last
#   populated, OR a pocket event no older than TABLE_CLEAR_POCKET_GRACE_MS
#   before the run (events during the run also count) must corroborate it;
# - TABLE_CLEAR_HARD_TIMEOUT_MS of continuous emptiness is trusted anyway,
#   so a clear whose final pocket event the camera missed can never hang the
#   match (nobody fully occludes every ball for 30 s straight).
const TABLE_CLEAR_MANY_BALLS := 3
const TABLE_CLEAR_SETTLE_MS := 5000
const TABLE_CLEAR_POCKET_GRACE_MS := 3000
const TABLE_CLEAR_HARD_TIMEOUT_MS := 30000
var _game_active: bool = false
var _seen_object_ball: bool = false
var _empty_since_ms: int = -1
var _last_many_balls_ms: int = -1
var _last_pocket_event_ms: int = -1
var _clear_refused_logged: bool = false

func _ready() -> void:
	print("asasasas")
	SignalBus.game_started.connect(_on_game_started)
	balls["WHITE"] = Vector2(0,0)
	balls["BLACK"] = Vector2(0,0)
	balls["YELLOW"] = Vector2(0,0)
	balls["BLUE"] = Vector2(0,0)
	balls["RED"] = Vector2(0,0)
	balls["PURPLE"] = Vector2(0,0)
	balls["MAROON"] = Vector2(0,0)
	balls["GREEN"] = Vector2(0,0)
	balls["ORANGE"] = Vector2(0,0)
	balls["YELLOW_STRIPE"] = Vector2(0,0)
	balls["BLUE_STRIPE"] = Vector2(0,0)
	balls["RED_STRIPE"] = Vector2(0,0)
	balls["PURPLE_STRIPE"] = Vector2(0,0)
	balls["MAROON_STRIPE"] = Vector2(0,0)
	balls["GREEN_STRIPE"] = Vector2(0,0)
	balls["ORANGE_STRIPE"] = Vector2(0,0)

	# This script runs twice (autoload singleton + scene-tree node under Pool).
	# The scene-tree instance is the one wired via Main.tscn to Referee, but the
	# scene-tree DataReceiver node's UDP bind loses the port race to the
	# DataReceiver autoload (autoloads init first), so it never receives real
	# packets. Route the autoload's REAL balls_received/pockets_received here
	# instead - but only for the scene-tree Observer, or the autoload Observer
	# would also self-connect and double-process every event.
	if get_parent() != null and get_parent().name == "Pool":
		DataReceiver.pockets_received.connect(_on_data_receiver_pockets_received)
		DataReceiver.balls_received.connect(_on_data_received)


func _on_game_started(_players) -> void:
	# Clear game-scoped state so a new match doesn't inherit pocket counts,
	# pocketed balls, or the first-frame guard from the previous game.
	striped_pocketed_count = 0
	full_pocketed_count = 0
	latest_data.clear()
	pocketEvent.clear()
	pocketed_balls.clear()
	is_first_frame = true
	ball_moved = false
	ball_moved_this_turn = false
	is_waiting_for_new_turn = false
	_still_since_ms = -1
	_anchor.clear()
	_displaced.clear()
	_oob_sightings.clear()
	first_ball_moved = false
	first_ball_color = null
	second_ball_moved = false
	second_ball_color = null
	for key in balls.keys():
		balls[key] = Vector2(0, 0)
	_game_active = true
	_seen_object_ball = false
	_empty_since_ms = -1
	_last_many_balls_ms = -1
	_last_pocket_event_ms = -1
	_clear_refused_logged = false
	print("[RULEDBG] New game: observer reset.")


func _on_data_received(data: Array) -> void:
	latest_data = data
	_report_balls_on_table()
	processData()


# Scans the current frame for object balls (everything except the cue) and
# drives two things: (1) reports them so the Referee can size a variable rack
# (Rotation), and (2) the table-cleared debounce that ends a play-to-clear
# match once no object balls remain.
func _report_balls_on_table() -> void:
	var colors: Array = []
	for ball in latest_data:
		var color = ball.get("ballColor", "")
		# Cue ball isn't part of the rack; UNKNOWN/unmapped colors are ignored
		# downstream by the Referee, but skip the obvious ones here.
		if color == "" or color == "WHITE" or colors.has(color):
			continue
		colors.append(color)

	if not colors.is_empty():
		SignalBus.rack_observed.emit(colors)

	_check_table_cleared(colors.size())


func _check_table_cleared(object_ball_count: int) -> void:
	if not _game_active:
		return
	if object_ball_count > 0:
		# Balls are present: remember we've seen the rack, reset the timer.
		_seen_object_ball = true
		_empty_since_ms = -1
		_clear_refused_logged = false
		if object_ball_count >= TABLE_CLEAR_MANY_BALLS:
			_last_many_balls_ms = Time.get_ticks_msec()
		return
	# Zero object balls this frame. Don't fire until the rack has actually been
	# seen at least once, so an empty frame before the break can't end the game.
	if not _seen_object_ball:
		return
	if _empty_since_ms < 0:
		_empty_since_ms = Time.get_ticks_msec()
	elif Time.get_ticks_msec() - _empty_since_ms >= TABLE_CLEAR_DEBOUNCE_MS:
		if not _table_clear_plausible():
			# A populated table vanishing in one step with no pocket event is an
			# occlusion (someone leaning over the table), not a clear. Keep
			# waiting: either the balls reappear (timer resets above) or the
			# hard timeout in _table_clear_plausible eventually trusts it.
			if not _clear_refused_logged:
				_clear_refused_logged = true
				print("[RULEDBG] Table-clear debounce expired but looks like occlusion (sudden loss, no recent pocket event) - holding off.")
			return
		_game_active = false  # fire once; player_won/draw will pause the match
		print("[RULEDBG] Table physically cleared (no object balls for ", TABLE_CLEAR_DEBOUNCE_MS, "ms).")
		SignalBus.table_cleared.emit()


# Whether the current zero-object-balls run looks like a real clear rather
# than a whole-table occlusion. See the TABLE_CLEAR_* constants for the
# reasoning behind each threshold.
func _table_clear_plausible() -> bool:
	var now := Time.get_ticks_msec()
	# Sustained emptiness is trusted unconditionally - a genuinely cleared
	# table stays empty, an occluding player does not stay for 30 s.
	if now - _empty_since_ms >= TABLE_CLEAR_HARD_TIMEOUT_MS:
		return true
	# A recent pocket event accounts for the last ball(s) leaving. Events
	# during the empty run make this difference negative, which also passes.
	if _last_pocket_event_ms >= 0 and _empty_since_ms - _last_pocket_event_ms <= TABLE_CLEAR_POCKET_GRACE_MS:
		return true
	# Never saw a populated table (tiny test racks): nothing to distinguish.
	if _last_many_balls_ms < 0:
		return true
	# The table visibly decayed to <= 2 balls well before going empty.
	# Anchored to the empty run's START, not now, so a long occlusion cannot
	# age its way into plausibility.
	return _empty_since_ms - _last_many_balls_ms >= TABLE_CLEAR_SETTLE_MS


func processData() -> void:
	ball_moved = false
	var confirmed_movement_colors: Array = []
	if not is_first_frame and not is_waiting_for_new_turn:
		for ball in latest_data:
			# Skip colors Observer does not know (e.g. "UNKNOWN" from the camera),
			# otherwise indexing balls[ball["ballColor"]] hits a missing key -> null -> crash.
			if not balls.has(ball["ballColor"]):
				continue
			if (ball["x"] == 0 and ball["y"] == 0) and not pocketed_balls.has(ball["ballColor"]):
				# (0,0) is the agreed off-table sentinel (see docs/GameMode/
				# physical-table-limitations.md), but a coordinate glitch can
				# also produce an exact (0,0) for a frame. Only a sentinel that
				# persists across consecutive sightings is a real off-table
				# ball; a one-frame value must not raise a false foul.
				_oob_sightings[ball["ballColor"]] = _oob_sightings.get(ball["ballColor"], 0) + 1
				if _oob_sightings[ball["ballColor"]] >= oob_confirm_sightings:
					print("bin out of bounds")
					out_of_bounds.emit()
			else:
				_oob_sightings[ball["ballColor"]] = 0
				
			# First sighting of this colour: that's its resting anchor, not a move.
			if not _anchor.has(ball["ballColor"]):
				_anchor[ball["ballColor"]] = Vector2(ball["x"], ball["y"])
				_displaced[ball["ballColor"]] = 0
				continue
			var anchor: Vector2 = _anchor[ball["ballColor"]]
			if absf(ball["x"] - anchor.x) <= movement_tolerance and absf(ball["y"] - anchor.y) <= movement_tolerance:
				_displaced[ball["ballColor"]] = 0  # back home: jitter or label flicker
			else:
				_displaced[ball["ballColor"]] = _displaced.get(ball["ballColor"], 0) + 1
			if _displaced[ball["ballColor"]] >= movement_confirm_sightings:
				# Durably away from its resting spot -> the ball really moved.
				# Re-anchor so it counts as still again once it settles.
				_anchor[ball["ballColor"]] = Vector2(ball["x"], ball["y"])
				_displaced[ball["ballColor"]] = 0
				if not ball_moved_this_turn:
					print("[RULEDBG] movement start: ", ball["ballColor"],
						" left (", anchor.x, ", ", anchor.y, ") for (", ball["x"], ", ", ball["y"], ")")
				ball_moved = true
				ball_moved_this_turn = true
				confirmed_movement_colors.append(ball["ballColor"])

	# Tracking frames do not guarantee ball order. Resolve the cue/object order
	# after scanning the whole frame so a simultaneous confirmation cannot call
	# an object ball the stroke's first mover simply because it appeared first in
	# the JSON array. If the fast cue was missed, object-ball movement itself is
	# evidence that a stroke happened, so infer WHITE and use that object as the
	# first-contact candidate instead of losing foul detection entirely.
	if not confirmed_movement_colors.is_empty():
		if not first_ball_moved:
			first_ball_color = "WHITE"
			first_ball.emit(first_ball_color)
			first_ball_moved = true
		for color in confirmed_movement_colors:
			if color != "WHITE" and not second_ball_moved:
				second_ball_color = color
				second_ball.emit(second_ball_color)
				second_ball_moved = true
				break
	
	for ball in latest_data:
		if not balls.has(ball["ballColor"]):
			continue
		balls[ball["ballColor"]].x = ball["x"]
		balls[ball["ballColor"]].y = ball["y"]
		if is_first_frame or is_waiting_for_new_turn:
			# Not observing a shot (menu / turn handover, incl. cue-ball-in-hand):
			# whatever the table looks like now IS the resting state.
			_anchor[ball["ballColor"]] = Vector2(ball["x"], ball["y"])
			_displaced[ball["ballColor"]] = 0

	if is_first_frame:
		is_first_frame = false
	
	if !ball_moved and !is_waiting_for_new_turn and ball_moved_this_turn:
		if _still_since_ms < 0:
			_still_since_ms = Time.get_ticks_msec()
		elif Time.get_ticks_msec() - _still_since_ms >= turn_end_still_ms:
			turn_ending.emit()
			print("Turn ended; checking rule result.")
			is_waiting_for_new_turn = true
			ball_moved_this_turn = false
			_still_since_ms = -1
	else:
		_still_since_ms = -1
	

func _on_data_receiver_pockets_received(pockets: Array) -> void:
	if Gamemanager.active_player == null:
		return
	if not pockets.is_empty():
		# Any pocket event - even an UNKNOWN one - is physical evidence that a
		# ball left the table; _table_clear_plausible uses this to tell a real
		# clear from a whole-table occlusion.
		_last_pocket_event_ms = Time.get_ticks_msec()
	#print("Bin drin")
	for pocketevents in pockets:
		var pocketed_color: String = pocketevents["ballColor"]
		# A physical ball can only be pocketed once. Camera retries or duplicate
		# network frames must not award it twice, inflate group counters, or add a
		# duplicate helper icon.
		# Object balls leave the rack permanently, while WHITE is returned after a
		# scratch and must remain detectable on later turns. UNKNOWN carries no
		# stable identity and is quarantined below.
		if pocketed_color != "WHITE" and pocketed_color != "UNKNOWN" \
				and pocketed_balls.has(pocketed_color):
			print("[RULEDBG] Duplicate pocket event ignored: ", pocketed_color)
			continue
		if pocketed_color != "WHITE" and pocketed_color != "UNKNOWN":
			pocketed_balls[pocketed_color] = true
		print("Pocket event received: pocket=" + str(pocketevents["pocket"]) + " ball=" + pocketevents["ballColor"])
		# A pot proves a shot happened even if the camera never confirmed the
		# flight visually - without this the turn could never end on such shots.
		ball_moved_this_turn = true
		# Quarantine UNKNOWN pots: the camera saw SOMETHING drop but could not
		# identify it (or a lost-ball heuristic fired on a hand near a pocket).
		# It must not credit the shooter (the rules' "pocketed" expectation),
		# join a group tally (repeated UNKNOWN pots would inflate
		# full_pocketed_count towards the 8-Ball win gate), or - on an open
		# 8-Ball table - assign the shooter a group. The shot still counts as
		# movement (above) so the turn can end normally; the rules then treat
		# it as "no credited pot" and switch the turn.
		if pocketevents["ballColor"] == "UNKNOWN":
			print("[RULEDBG] UNKNOWN pocket event quarantined: not counted, not forwarded to rules (pocket=", pocketevents["pocket"], ")")
			continue
		pocketed.emit(pocketevents)
		# display_pottedball is now emitted by Referee.compare(), once the
		# turn's legality is known, so credit can go to the opponent on a foul.
		
		if pocketevents["ballColor"].ends_with("_STRIPE"):
			striped_pocketed_count += 1
			if striped_pocketed_count >= 7:
				print("Alle Striped eingelocht!")
				all_striped_pocketed.emit()
		elif pocketevents["ballColor"] != "WHITE" and pocketevents["ballColor"] != "BLACK":
			full_pocketed_count += 1
			if full_pocketed_count >= 7:
				print("Alle Vollen eingelocht")
				all_full_pocketed.emit()



func _on_start_new_turn() -> void:
	print("Starting new turn.")
	is_waiting_for_new_turn = false
	first_ball_moved = false
	first_ball_color = null
	second_ball_moved = false
	second_ball_color = null
