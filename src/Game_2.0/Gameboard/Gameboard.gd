extends Node

@onready var field_coordinates = get_node("/root/Pool/Helpers/FieldCoordinates")

var walls : Dictionary = {}
var pockets : Dictionary = {}

var balls : Dictionary = {}
var balls_out_of_vision : Dictionary = {}
var pocketed_balls : Dictionary = {}
var moving_balls : Array = [] # Balls that moved this turn. In order of movement
var first_hit_ball :String #Ball Name
var balls_that_hit_wall : Array = [] #Ballnames that have hit a wall
var balls_that_hit_wall_counter : int = 0 #how many unique balls have hit a wall

var current_moving : bool
var last_moving : bool = false

var pocketed_this_round : Dictionary

var current_cue : Dictionary = {}  # latest valid cue from tracking; consumed by rendering (TICKET-C)

var max_turn_timer: Timer

signal turn_over

func send_to_logger():
	GameLogger.add_log(self.name,"walls",str(walls))
	GameLogger.add_log(self.name,"pockets",str(pockets))
	GameLogger.add_log(self.name,"balls",str(balls))
	GameLogger.add_log(self.name,"balls_out_of_vision",str(balls_out_of_vision))
	GameLogger.add_log(self.name,"moving_balls",str(moving_balls))
	GameLogger.add_log(self.name,"balls_that_hit_wall",str(balls_that_hit_wall))
	GameLogger.add_log(self.name,"balls_that_hit_wall_counter",str(balls_that_hit_wall_counter))
	GameLogger.add_log(self.name,"current_moving",str(current_moving))
	GameLogger.add_log(self.name,"last_moving",str(last_moving))
	GameLogger.add_log(self.name,"pocketed_this_round",str(pocketed_this_round))

func _physics_process(_delta):
	send_to_logger()

# Called when the node enters the scene tree for the first time.
func _ready():
	init_timer()
	init_walls()
	init_pockets()
	init_balls()
	init_data_receiver()

func init_timer():
	max_turn_timer = Timer.new()
	max_turn_timer.one_shot = true
	max_turn_timer.wait_time = 5.0
	max_turn_timer.timeout.connect(on_timer_timeout)
	self.add_child(max_turn_timer)

func init_walls():
	var walls_node = get_node_or_null("/root/Pool/Walls")
	if walls_node == null:
		print("Error: Walls node not found!")
		return
	var _walls = walls_node.get_children()
	for wall in _walls:
		if wall is Wall:
			walls[wall.name.to_lower()] = wall
			wall.area_entered.connect(on_wall_entered)
		else:
			print("Warning: Non-Wall node found in Walls: ", wall.name)

func init_pockets():
	var pockets_node = get_node_or_null("/root/Pool/Pockets")
	if pockets_node == null:
		print("Error: Pockets node not found!")
		return
	var _pockets = pockets_node.get_children()
	for pocket in _pockets:
		if pocket is Pocket:
			pockets[pocket.name.to_lower()] = pocket
			pocket.area_entered.connect(on_pocket_entered)
		else:
			print("Warning: Non-Pocket node found in Pockets: ", pocket.name)

func init_balls():
	pocketed_balls = {}
	var balls_node = get_node_or_null("/root/Pool/Kugeln")
	if balls_node == null:
		print("Error: Balls node not found!")
		return
	var _balls = balls_node.get_children()
	for ball in _balls:
		if ball is Ball:
			balls[ball.name.to_lower()] = ball
			ball.starts_moving.connect(on_ball_starts_moving)
		else:
			print("Warning: Non-Ball node found in Kugeln: ", ball.name)
	

func init_data_receiver():
	DataReceiver.balls_received.connect(_on_data_receiver_balls_received)
	DataReceiver.moving_received.connect(on_moving_data_received)

# Emit Signal that turn is over and clear turn dependent variables
func turn_start():
	print("Turn Started")
	clear()
	max_turn_timer.start()
	
func turn_is_over():
	max_turn_timer.stop()
	turn_over.emit()
	clear()

func clear():
	moving_balls.clear()
	balls_that_hit_wall.clear()
	balls_that_hit_wall_counter = 0
	first_hit_ball = ""
	
	for key in balls.keys():
		balls[key].moved_this_turn = false
	
#SIGNAL FUNCTIONS

# Tracks balls that have hit an wall and increases counter
func on_wall_entered(area : Area2D):
	if area is Ball:
		var lowered_ball_name = area.name.to_lower()
		if not lowered_ball_name in balls_that_hit_wall:
			balls_that_hit_wall.append(lowered_ball_name)
			balls_that_hit_wall_counter = balls_that_hit_wall.size()

func on_pocket_entered(area : Area2D):
	if area is Ball:
		if area.name in balls_out_of_vision.keys():
			pocketed_this_round[area.name] = area
		else:
			print("Warning: Ball ", area.name, " pocketed but not in balls_out_of_vision")

# adds moving balls into array
func on_ball_starts_moving(ball_name : String):
	print(ball_name)
	moving_balls.append(ball_name.to_lower())
	#Befürchtung dass dies jeden Frame gesendet wird
	if moving_balls[0]:
		if moving_balls[0] is String:
			first_hit_ball = moving_balls[0]
		else:
			print("Error: First moving ball entry is not a string: ", moving_balls[0])

func on_moving_data_received(is_moving : bool):
	current_moving = is_moving
	
	if not current_moving and last_moving:
		turn_start()
	
	last_moving = current_moving

# Confirmation timout if the balls really stopped moving and declares turn over of the did
func on_timer_timeout():
	if not current_moving:
		print("Max turn time reached – ending turn.")
		turn_is_over()
		
func get_ball_name_from_color(ball_color: String) -> String:
	match ball_color:
		"WHITE":
			return "0_w"  # ball_1 (Cue Ball)
		"YELLOW":
			return "1_y_f"  # ball_2
		"BLUE":
			return "2_bl_f"  # ball_3
		"RED":
			return "3_r_f"  # ball_4
		"PURPLE":
			return "4_p_f"  # ball_5
		"ORANGE":
			return "5_o_f"  # ball_6
		"GREEN":
			return "6_g_f"  # ball_7
		"MAROON":
			return "7_br_f"  # ball_8
		"BLACK":
			return "8_black"  # ball_9
		"YELLOW_STRIPE":
			return "9_y_h"  # ball_10
		"BLUE_STRIPE":
			return "10_bl_h"  # ball_11
		"RED_STRIPE":
			return "11_r_h"  # ball_12
		"PURPLE_STRIPE":
			return "12_p_h"  # ball_13
		"ORANGE_STRIPE":
			return "13_o_h"  # ball_14
		"GREEN_STRIPE":
			return "14_g_h"  # ball_15
		"MAROON_STRIPE":
			return "15_br_h"  # ball_16 
		_:
			return "UNKNOWN"  # Unbekannte Farbe

func _on_data_receiver_balls_received(received_balls: Array) -> void:
	if field_coordinates == null:
		print("Error: field_coordinates is null")
		return
	var field_origin = field_coordinates.global_position
	var field_size = field_coordinates.size
	var field_end = field_origin + field_size
	
	var seen_balls := {}
	# Verarbeite jeden Ball, der empfangen wurde
	for ball_data in received_balls:
		# Überprüfen, ob der Ball gültige Daten hat
		if not ball_data.has("ballColor") or not ball_data.has("x") or not ball_data.has("y"):
			print("Warning: Invalid ball data received: ", ball_data)
			continue

		var color = get_ball_name_from_color(ball_data["ballColor"])
		if color == "UNKNOWN":
			print("Warning: Unknown ball color received: ", ball_data["ballColor"])
			continue
		seen_balls[color] = true  # Merken, dass dieser Ball gesehen wurde

		# Wenn der Ball in der balls-Liste vorhanden ist, seine Position aktualisieren
		if balls.has(color):
			if pocketed_balls.has(color):
				pocketed_balls.erase(color)
			var x = ball_data["x"]
			var y = ball_data["y"]
			if not (x is float or x is int) or not (y is float or y is int):
				print("Error: Invalid x or y coordinates for ball ", color, ": x=", x, ", y=", y)
				continue
			var pos_x = lerp(field_origin.x, field_end.x, x)
			var pos_y = lerp(field_origin.y, field_end.y, y)
			var pos = Vector2(pos_x, pos_y)  # Position in den richtigen Bereich setzen
			balls[color].position = pos
			# Ball is currently tracked: make sure it is shown and no longer counted as out of vision
			balls[color].visible = true
			balls_out_of_vision.erase(color)

	# Alle Bälle, die nicht in received_balls enthalten sind, gelten als "aus dem Spiel"
	for key in balls.keys():
		if not seen_balls.has(key):
			balls_out_of_vision[key] = balls[key]  # Ball aus dem Spiel entfernen
			balls[key].visible = false  # Hide balls that are not part of the current frame
			#print("Ball aus dem Spiel: ", key)


# Wired via Main.tscn [connection] (scene-node DataReceiver), so only the
# scene-node Gameboard receives it. DataReceiver only emits validated,
# non-zero cues; values are still camera-normalised (0-1, unmapped).
func _on_data_receiver_cue_received(cue: Dictionary) -> void:
	current_cue = cue


# Read cue state through this, never through `current_cue` directly: this
# script runs twice (autoload + scene node) and only the scene-node instance
# is fed by the Main.tscn connection, so the autoload's own `current_cue`
# stays empty forever. Resolving the scene node at call time makes the
# accessor correct on either instance - same pattern as are_balls_visible().
func get_current_cue() -> Dictionary:
	var gameboard = get_node_or_null("/root/Pool/Gameboard")
	return gameboard.current_cue if gameboard != null else {}


func _on_referee_remove_pocketed_ball(color: String) -> void:
	var name = get_ball_name_from_color(color)
	if name == "UNKNOWN" or not balls.has(name):
		push_warning("Ignoring pocketed-ball removal for unknown color: " + color)
		return
	pocketed_balls[name] = balls[name]
	var outside = Vector2(0, 0)
	balls[name].position = outside
	#print("removed " + color)


# --- Virtual-ball projection toggle ---
# Hides/shows the Kugeln parent node instead of the individual balls:
# _on_data_receiver_balls_received() rewrites each ball's `visible` every
# tracking frame, but never touches the parent, so the parent flag survives.
# Kugeln.visible is the single source of truth (no separate flag, because this
# script runs twice: as autoload and as scene node, and two flags would desync).

func are_balls_visible() -> bool:
	var kugeln = get_node_or_null("/root/Pool/Kugeln")
	return kugeln != null and kugeln.visible

func set_balls_visible(value: bool) -> void:
	var kugeln = get_node_or_null("/root/Pool/Kugeln")
	if kugeln != null:
		kugeln.visible = value

func toggle_balls_visibility() -> void:
	set_balls_visible(not are_balls_visible())

func _unhandled_input(event: InputEvent) -> void:
	# The autoload instance (field_coordinates == null) must not also react,
	# otherwise every key press toggles twice and cancels itself out.
	if field_coordinates == null:
		return
	if event.is_action_pressed("toggle_ball_view"):
		toggle_balls_visibility()
		get_viewport().set_input_as_handled()
	if event.is_action_pressed("reset_data_flow"):
		_request_data_flow_reset()
		get_viewport().set_input_as_handled()


# "Reset Data Flow" (R key): full match restart (same mode, same players) - the
# recovery for false pocket events fired by table setup after game_start()
# (design: local-notes/bug-fix/False-Ball-Pocketed-Event-2026-07-16.md). Only
# reacts while a helper screen is up: "Back to menu" does not clear
# Gamemanager.active_player, so without this gate a stale roster could restart
# the previous match while the user is browsing the menus.
# Same 3s-quiet rule as the pre-game preparation gate (one-pocket-setup.gd):
# a pocket candidate born while the operator fixed the table fires up to ~2s
# later - without the wait it would land INSIDE the freshly reset match and
# reintroduce the exact bug the reset exists to cure.
const POCKET_QUIET_MS := 3000
var _reset_in_flight: bool = false

func _request_data_flow_reset() -> void:
	if _reset_in_flight:
		return  # key repeat / double click while we are already waiting
	var current_screen = _find_helper_screen()
	if current_screen == null:
		print("Reset Data Flow ignored: no match screen active.")
		return
	if current_screen.is_queued_for_deletion():
		return  # a reset (or another screen swap) is already in flight
	_reset_in_flight = true
	# Events arriving during the wait land in the DOOMED old match state,
	# which is wiped moments later - so they are harmless by construction.
	await _wait_for_pocket_quiet()
	_reset_in_flight = false
	# Re-validate: the wait can span seconds and the match may have ended or
	# been left in the meantime.
	current_screen = _find_helper_screen()
	if current_screen == null or current_screen.is_queued_for_deletion():
		print("Reset Data Flow abandoned: match screen went away while waiting.")
		return
	if not Gamemanager.reset_data_flow():
		return
	_reload_helper_screen(current_screen.get_parent())


func _wait_for_pocket_quiet() -> void:
	var announced := false
	while true:
		var last: int = DataReceiver.last_pocket_event_ms
		if last < 0 or Time.get_ticks_msec() - last >= POCKET_QUIET_MS:
			if announced:
				print("Reset Data Flow: pipeline quiet, proceeding.")
			return
		if not announced:
			announced = true
			print("Reset Data Flow: waiting for the camera pipeline to go quiet...")
		await get_tree().process_frame


# The UI scenes are swapped in and out of a container INSIDE the menu window
# (currently MenuWindowScene/Main - each scene's change_subviewport_content
# swaps the children of its own get_parent(), so the container is wherever the
# first menu scene happened to live, NOT the window root). Find the helper
# screen by its scene path instead of hardcoding that container.
func _find_helper_screen() -> Node:
	var menu_window = get_node_or_null("/root/Pool/StartSubViewport/MenuWindowScene")
	if menu_window == null:
		return null
	var queue: Array = [menu_window]
	while not queue.is_empty():
		var node: Node = queue.pop_front()
		if String(node.scene_file_path).contains("/HelperScreen/"):
			return node
		for child in node.get_children():
			queue.append(child)
	return null


# Mirrors the fresh-start flow (one-pocket-setup.gd: game_start(), then swap in
# the helper screen): the NEW instance is what empties the trays and counters -
# helper screens do not listen to game_started. Keep the path mapping in sync
# with one-pocket-setup.gd._on_start_anyway_button_pressed.
func _reload_helper_screen(host: Node) -> void:
	var ref = get_tree().get_first_node_in_group("Referee")
	var scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen.tscn"
	if ref != null and ref.ruleset_name == "NineBall":
		scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen-nine-ball.tscn"
	elif ref != null and ref.ruleset_name == "Cutthroat":
		scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen-cutthroat.tscn"
	elif ref != null and ref.ruleset_name == "OnePocket":
		scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen-one-pocket.tscn"
	for child in host.get_children():
		child.queue_free()
	# One frame so the old, same-named helper screen is really gone before the
	# replacement is added - avoids an "@...@" auto-rename on the new instance.
	await get_tree().process_frame
	host.add_child(load(scene_path).instantiate())
