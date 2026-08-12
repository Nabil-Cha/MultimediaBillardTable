extends Node
# Dokumentation zu UDP Server https://docs.godotengine.org/en/stable/classes/class_udpserver.html
# Dokumentation zu Signalen https://docs.godotengine.org/en/4.0/classes/class_signal.html#class-signal-method-connect: Hier für das Entfernen aus der balls-Liste, wenn Ball gelöscht wird
# Dokumentation zu JSON https://docs.godotengine.org/de/4.x/classes/class_json.html
var udp := PacketPeerUDP.new()
var port := 5005

signal data_received(data : Dictionary)
signal moving_received(moving : bool)
signal balls_received(balls : Dictionary)
signal pockets_received(pockets : Dictionary)
signal cue_received(cue : Dictionary)

const MyProto = preload("res://proto_tracking_proc.gd")
const BALL_COLOR_MAP = {
	0: "UNKNOWN",
	1: "BLACK",
	2: "WHITE",
	3: "YELLOW",
	4: "BLUE",
	5: "RED",
	6: "PURPLE",
	7: "MAROON",	
	8: "GREEN",
	9: "ORANGE",
	10: "YELLOW_STRIPE",
	11: "BLUE_STRIPE",
	12: "RED_STRIPE",
	13: "PURPLE_STRIPE",
	14: "MAROON_STRIPE",
	15: "GREEN_STRIPE",
	16: "ORANGE_STRIPE"
}

const BALL_COLOR_MAP_POCKET_EV = {
	0: "YELLOW",
	1: "BLUE",
	2: "RED",
	3: "PURPLE",
	4: "ORANGE",
	5: "GREEN",
	6: "MAROON",
	7: "BLACK",
	8: "YELLOW_STRIPE",
	9: "BLUE_STRIPE",
	10: "RED_STRIPE",
	11: "PURPLE_STRIPE",
	12: "ORANGE_STRIPE",
	13: "GREEN_STRIPE",
	14: "MAROON_STRIPE",
	15: "UNKNOWN",
	16: "WHITE"
}

# The base colors of the game vocabulary; pocket-event colors are one of these
# bare ("YELLOW") or with a _STRIPE suffix ("YELLOW_STRIPE").
const KNOWN_POCKET_COLORS = ["WHITE", "BLACK", "YELLOW", "BLUE", "RED", "PURPLE", "ORANGE", "GREEN", "MAROON"]

# Required fields of the camera's cue object. The tracker sends the rear/front
# tape markers as back_x/back_y (rear) and front_x/front_y (front); it also sends
# a pre-computed tip and an explicit "detected" flag and "player" (1/2).
# (Older contract used red_x/blue_x — the ball_cue_tracking tracker renamed these.)
const CUE_FIELDS = ["back_x", "back_y", "front_x", "front_y", "offset"]

# Hold a ball's last-known data when the camera briefly loses it, so it does not
# blink off the projected table. A held ball is replaced the instant a real
# sighting arrives, and expires after BALL_HOLD_MS without one. Keep this SHORT:
# it is how long a genuinely lost (or fast-moving, briefly-untracked) ball stays
# frozen at a stale spot, so a big value makes tracking feel laggy. ~300 ms
# bridges a normal detection flicker without a visible freeze.
const BALL_HOLD_MS := 300
var _ball_cache: Dictionary = {}  # ballColor -> { "ball": Dictionary, "ts": int (ms) }

# Pocket-event quarantine: a pocket event for a ball the camera reported on the
# table only moments ago is suspicious (misclassification/occlusion can defeat
# the C++ side's own guards). Such events are held and only released once the
# ball actually stops being sighted; genuine pockets (ball already missing ~2s
# by the time the event fires) pass through with zero added latency. WHITE and
# UNKNOWN always bypass: the sim respots the cue ball 1-2 frames after a
# scratch, and UNKNOWN is quarantined downstream in observer.gd already.
# Plain consts (NOT @export): Inspector values would not reach the autoload.
const POCKET_SUSPECT_RECENT_MS := 1000  # ball seen this recently at event arrival => suspicious
const POCKET_RELEASE_UNSEEN_MS := 300   # unseen this long AFTER arrival => genuine, release
const POCKET_DROP_SIGHTINGS := 3        # real sightings after arrival => false event, drop
const POCKET_MAX_HOLD_MS := 3000        # fail-open cap for flickering visibility
var _last_seen_ms: Dictionary = {}      # ballColor -> ticks_msec of last real sighting
var _pending_pockets: Dictionary = {}   # ballColor -> { "event": Dictionary, "arrived_ms": int, "sightings": int }

# Wall-clock (ticks ms) of the last NON-EMPTY pocketEvents frame, stamped
# regardless of game state. The pre-game preparation gate and Reset Data Flow
# read this to prove the camera pipeline has drained (a pocket candidate fires
# up to ~2s after the ball physically disappears). The Observer's own
# _last_pocket_event_ms is stamped BEHIND its active_player gate, so it never
# sees pre-start events - hence this stamp lives at the source. The camera
# sends an empty "pocketEvents":[] in every frame; only real events count.
var last_pocket_event_ms: int = -1

func _ready():
	var err = udp.bind(port)
	if err != OK:
		push_error("DataReceiver: failed to bind UDP port %d (error %d)" % [port, err])
	else:
		print("DataReceiver: listening for UDP tracking data on port ", port)

func _physics_process(_delta):
	# Drain every packet waiting this frame - a burst (e.g. a position frame
	# plus a pocket event landing in the same tick) must not leave the second
	# packet sitting in the socket buffer until next frame.
	while udp.get_available_packet_count() > 0:
		var packet := udp.get_packet()
		var text := packet.get_string_from_utf8()
		var json_event = JSON.parse_string(text)
		if json_event == null:
			print("Warning: JSON was invalid or not correctly formatted.")
			continue
		process_data(json_event)
	_tick_pocket_quarantine()

# Data distribution via Signals
func process_data(data : Dictionary):
	#data_received.emit(data)
#_on_data_receiver_balls_received
	var moving = data.get("moving", false)
	moving_received.emit(moving)

	if data.has("balls") and typeof(data["balls"]) == TYPE_ARRAY:
		# Normalize the camera vocabulary to the game vocabulary so the projection
		# can pick the right ball sprite. The camera sends color and type in two
		# separate fields (e.g. "Yellow" + "Striped"); the game expects the type
		# folded into the color name ("YELLOW" for solid, "YELLOW_STRIPE" for striped).
		for ball in data["balls"]:
			var color := String(ball.get("ballColor", "")).to_upper()  # "Yellow" -> "YELLOW"
			# Append _STRIPE for striped balls, but never for the cue (white) or 8 (black).
			if String(ball.get("ballType", "")) == "Striped" and color != "WHITE" and color != "BLACK":
				color += "_STRIPE"  # "YELLOW" -> "YELLOW_STRIPE"
			ball["ballColor"] = color
		balls_received.emit(_apply_ball_hold(data["balls"]))
	elif data.has("pocketEvents"):
		print("Received pocket-only tracking frame; no balls array included.")
	else:
		print("Warning: received tracking frame without a valid balls array.")
		
	if data.has("pocketEvents") and typeof(data["pocketEvents"]) == TYPE_ARRAY:
		if not data["pocketEvents"].is_empty():
			# Written to the AUTOLOAD explicitly: this script runs twice
			# (autoload receives UDP, the Main.tscn scene node receives MQTT),
			# and readers poll the autoload - a stamp on the scene instance
			# would be invisible to them.
			DataReceiver.last_pocket_event_ms = Time.get_ticks_msec()
		# Same normalization as the balls array above, but for pocket events:
		# the camera sends its combined display label ("Yellow Striped",
		# "Yellow Solid", sometimes just "White" or "Unknown") while the rules
		# match on the game vocabulary ("YELLOW_STRIPE"/"YELLOW"/"WHITE").
		# Simulation events are already in game vocabulary and pass through
		# unchanged (see the fast path in normalize_pocket_color).
		var released_events := []
		for pocket_event in data["pocketEvents"]:
			var color = normalize_pocket_color(String(pocket_event.get("ballColor", "")))
			pocket_event["ballColor"] = color
			# WHITE/UNKNOWN bypass the quarantine (see consts above). A ball the
			# camera has not reported recently is a genuine pocket: it has already
			# been missing ~2s by the time the C++ side emits the event.
			var now := Time.get_ticks_msec()
			if color == "UNKNOWN" or color == "WHITE" \
					or not _last_seen_ms.has(color) \
					or now - int(_last_seen_ms[color]) > POCKET_SUSPECT_RECENT_MS:
				# A potted ball must stop being held, or it would ghost on the
				# table for up to BALL_HOLD_MS after it has left.
				_ball_cache.erase(color)
				released_events.append(pocket_event)
			elif _pending_pockets.has(color):
				print("[RULEDBG] Pocket event ignored: %s already quarantined" % color)
			else:
				print("[RULEDBG] Pocket event quarantined (%s seen %dms ago)" % [color, now - int(_last_seen_ms[color])])
				_pending_pockets[color] = { "event": pocket_event, "arrived_ms": now, "sightings": 0 }
		pockets_received.emit(released_events)

	# Cue ingestion: emit only for real detections. The camera ALWAYS sends
	# "cue" and signals "no cue detected" with all-zero tape coordinates
	# (offset stays 29.0); the simulation omits the key entirely. Both are
	# normal -> no warning, no emit. Values pass through unmapped (0-1
	# camera-normalised); mapping to field coordinates is the renderer's job.
	if data.has("cue") and typeof(data["cue"]) == TYPE_DICTIONARY:
		var cue = data["cue"]
		if _is_valid_cue(cue):
			if GameLogger.DEBUG:
				print("[CUE] ", cue)
			cue_received.emit(cue)


# Fills gaps in the live ball list with recently-seen balls, so a ball the camera
# drops for a few frames keeps showing at its last position instead of blinking
# out. Held balls are refreshed by any real sighting and expire after
# BALL_HOLD_MS. UNKNOWN and the (0,0) out-of-bounds sentinel are never held.
func _apply_ball_hold(live_balls: Array) -> Array:
	var now := Time.get_ticks_msec()
	var seen := {}
	for ball in live_balls:
		var color := String(ball.get("ballColor", ""))
		if color == "" or color == "UNKNOWN":
			continue
		if ball.get("x", 0) == 0 and ball.get("y", 0) == 0:
			_ball_cache.erase(color)  # binned / out of bounds: nothing to hold
			continue
		_ball_cache[color] = { "ball": ball.duplicate(), "ts": now }
		seen[color] = true
		_last_seen_ms[color] = now
		# A quarantined pocket event whose ball keeps getting sighted is a false
		# event; enough real sightings prove the ball is still on the table.
		if _pending_pockets.has(color):
			_pending_pockets[color]["sightings"] += 1
			if _pending_pockets[color]["sightings"] >= POCKET_DROP_SIGHTINGS:
				print("[RULEDBG] Pocket event dropped: %s re-seen on table" % color)
				_pending_pockets.erase(color)
	var merged := live_balls.duplicate()
	for color in _ball_cache.keys():
		if seen.has(color):
			continue
		if now - int(_ball_cache[color]["ts"]) <= BALL_HOLD_MS:
			merged.append(_ball_cache[color]["ball"])
		else:
			_ball_cache.erase(color)  # missing too long: let it disappear
	return merged


# Releases quarantined pocket events once their ball has genuinely stopped
# being sighted (POCKET_RELEASE_UNSEEN_MS after the later of arrival / last
# sighting), or fail-open after POCKET_MAX_HOLD_MS so flickering visibility can
# never swallow a real pocket. Ticked from _physics_process on both instances.
func _tick_pocket_quarantine() -> void:
	if _pending_pockets.is_empty():
		return
	var now := Time.get_ticks_msec()
	for color in _pending_pockets.keys():
		var pending: Dictionary = _pending_pockets[color]
		var quiet_since: int = maxi(int(pending["arrived_ms"]), int(_last_seen_ms.get(color, 0)))
		var held_ms: int = now - int(pending["arrived_ms"])
		if now - quiet_since >= POCKET_RELEASE_UNSEEN_MS or held_ms >= POCKET_MAX_HOLD_MS:
			print("[RULEDBG] Pocket event released after %dms hold: %s" % [held_ms, color])
			_pending_pockets.erase(color)
			# Re-stamp at release: quiet-window gates (3000ms) could otherwise
			# expire exactly as a max-hold event lands.
			DataReceiver.last_pocket_event_ms = now
			_ball_cache.erase(color)
			pockets_received.emit([pending["event"]])


func _is_valid_cue(cue: Dictionary) -> bool:
	for key in CUE_FIELDS:
		if not cue.has(key) or not (cue[key] is float or cue[key] is int):
			return false
	# The camera sends an explicit "detected" bool; no-cue frames are detected=false
	# (with all-zero coordinates). Prefer it; fall back to the all-zero sentinel.
	if cue.has("detected"):
		return cue["detected"] == true
	return cue["back_x"] != 0.0 or cue["back_y"] != 0.0 \
		or cue["front_x"] != 0.0 or cue["front_y"] != 0.0


# Normalizes a pocket-event color string to the game vocabulary.
# Camera labels (see Camera_Tracking buildPocketLabel): "<Color> Solid",
# "<Color> Striped", a bare "<Color>", a bare type ("Solid"/"Striped") when
# the color is unknown, or "Unknown".
func normalize_pocket_color(raw: String) -> String:
	# Fast path: already game vocabulary (this is what the simulation sends) -
	# returned unchanged so the simulation path stays byte-identical.
	var base = raw
	if base.ends_with("_STRIPE"):
		base = base.substr(0, base.length() - 7)
	if KNOWN_POCKET_COLORS.has(base):
		return raw

	# Camera label: first token is the color, optional second token the type.
	var tokens = raw.strip_edges().split(" ", false)
	if tokens.size() == 0:
		return "UNKNOWN"
	var color = tokens[0].to_upper()
	if not KNOWN_POCKET_COLORS.has(color):
		return "UNKNOWN"
	# Never fold a type into the cue or 8-ball: a mostly-white cue ball can be
	# misclassified as "Striped" by the type detector, and "WHITE_STRIPE" /
	# "BLACK_STRIPE" do not exist in the game vocabulary.
	if color == "WHITE" or color == "BLACK":
		return color
	if tokens.size() > 1 and tokens[1].to_upper() == "STRIPED":
		return color + "_STRIPE"
	return color

func _on_mqtt_data_received(data: PackedByteArray) -> void:
	var text_from_event = data.get_string_from_utf8() # Parse from bytes to text
	var json_event = JSON.parse_string(text_from_event) # From text as JSON, so process data can retreive the information

	# Check JSON format
	if json_event == null: 
		print("Warning: JSON was invalid or not correctly formated.")
		return

	process_data(json_event)



	
func balls_to_dict(frame: MyProto.Frame) -> Dictionary:
	var array := []
	
	for ball in frame.get_balls():
		var color_enum = ball.get_ballColor()
		var color_str = BALL_COLOR_MAP.get(color_enum, "UNKNOWN")

		# Skip only this ball so one UNKNOWN detection does not discard the whole frame
		if color_str == "UNKNOWN":
			push_warning("Skipping UNKNOWN ball")
			continue
			
		array.append({
			"ballColor": color_str,
			"x": ball.get_x(),
			"y": ball.get_y()
		})

	var result = {"balls": []}
	result["balls"] = array
	return result
	
func pockets_to_dict(frame: MyProto.Frame) -> Dictionary:
	var array := []
	for pocketEvent in frame.get_pocketEvents():
		var color_enum = pocketEvent.get_ballColor()
		var color_str = BALL_COLOR_MAP_POCKET_EV.get(color_enum, "UNKNOWN")
		
		array.append({
			"ballColor": color_str,
			"pocket": pocketEvent.get_pocket()
		})
	
	var result = {"pocketEvents": []}
	result["pocketEvents"] = array
	return result
