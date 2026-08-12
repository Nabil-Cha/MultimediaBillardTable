extends Node

@export var ball_scene : PackedScene
@export var ball_status : PackedScene

@onready var ball_list:= $UIPanel/BallList
# reference to calcualte usable coordiantes
@onready var field_coordinates = $Table/Helpers/FieldCoordinates

#game variables
var ball_images := []
var cue_ball
const START_POS := Vector2(310, 340)
const MAX_POWER := 8.0
var taking_shot : bool
var match_ended: bool = false
const MOVE_THRESHOLD := 5.0
var cue_ball_potted : bool
var potted := []
var ball_status_map = {}

var _time_since_last_print := 0.0
var print_interval := 0.5

var selected_ball: Node = null
var active_scenario_name := ""

# Color (ball_status_map "color" index, ball_num - 1) of the MOST RECENTLY
# pocketed object ball - deliberately capped at one entry (overwritten on
# every pot, emptied on respawn): the B key may only undo the last pot, so
# repeated presses can never resurrect legally scored balls the game-side
# rack model no longer expects. The B key respawns it at the foot spot - the
# sim's stand-in for physically placing a ball back on the real table, which
# One Pocket's spotting popup requires (neutral-pocket and foul-voided balls
# return to play).
var pocketed_history := []


signal point_event

# Rule-test scenarios (Eight Ball + Cutthroat)
# Each scenario defines which balls to place and at which fixed positions.
# Cue ball position is defined separately via "cue_pos".
# To add a new scenario: add a new entry here — no other code needs to change.
const SCENARIOS = {
	"eight_ball_cue_ball_pocket_foul": {
		# Tests: white_pocketed
		# Cue ball pocket foul sends a WHITE pocket event after the table state is visible.
		"balls": [1, 2, 3],
		"positions": [
			Vector2(600, 340),
			Vector2(700, 340),
			Vector2(800, 340)
		],
		"cue_pos": Vector2(1070, 560),
		"pocket_event_delay": 1.0,
		"pocket_events": [
			{
				"hole": 3,
				"color": 16
			}
		]
	},
	"eight_ball_wrong_first_hit": {
		# Tests: own_first
		# Player is FULL (1-7), but stripe (9) is directly between cue and own balls
		"balls": [9, 1, 2],
		"positions": [
			Vector2(450, 340),
			Vector2(650, 340),
			Vector2(750, 340)
		],
		"cue_pos": Vector2(310, 340)
	},
	"eight_ball_black_pocketed_early": {
		# Tests: black_pocketed
		# 8-ball near pocket, full and stripe balls still on table.
		# Sends a BLACK pocket event before the active player has cleared a group.
		"balls": [8, 1, 2, 9, 10],
		"positions": [
			Vector2(150, 120),
			Vector2(500, 340),
			Vector2(600, 340),
			Vector2(700, 340),
			Vector2(800, 340)
		],
		"cue_pos": Vector2(310, 340),
		"pocket_event_delay": 1.0,
		"pocket_events": [
			{
				"hole": 2,
				"color": 7
			}
		]
	},
	"eight_ball_legal_own_ball_pocketed": {
		# Tests: own_pocketed
		# Player is FULL, one full ball lined up near pocket — legal pocket
		"balls": [1, 2, 9, 10, 8],
		"positions": [
			Vector2(150, 120),
			Vector2(600, 340),
			Vector2(700, 400),
			Vector2(800, 300),
			Vector2(500, 200)
		],
		"cue_pos": Vector2(310, 340)
	},
	"eight_ball_black_ball_win": {
		# Tests: the legal Eight Ball WIN path (Referee.player_won)
		# Drives the whole win sequence through pocket events alone:
		# pocketing all 7 fulls assigns the active player the FULL group and
		# makes the Observer emit all_full_pocketed; the final BLACK pocket then
		# satisfies Referee's win condition (all_full_pocketed + FULL + black).
		# The 8-ball is placed near a pocket only for visual context — the rule
		# outcome comes entirely from the pocket_events sequence below.
		"balls": [8],
		"positions": [
			Vector2(150, 120)
		],
		"cue_pos": Vector2(310, 340),
		"pocket_event_delay": 1.0,
		"pocket_event_interval": 0.2,
		# Pocket-event color indices follow Game_2.0's BALL_COLOR_MAP_POCKET_EV:
		# 0-6 = the seven fulls (YELLOW..MAROON), 7 = BLACK.
		"pocket_events": [
			{ "hole": 0, "color": 0 },
			{ "hole": 1, "color": 1 },
			{ "hole": 2, "color": 2 },
			{ "hole": 3, "color": 3 },
			{ "hole": 4, "color": 4 },
			{ "hole": 5, "color": 5 },
			{ "hole": 0, "color": 6 },
			{ "hole": 1, "color": 7 }
		]
	},
	"cutthroat_scratch_foul": {
		# Tests (Cutthroat): white_pocketed outranks pocketed — a scratch that
		# also drops an opponent ball must still switch the turn with the
		# scratch foul message. Ball 6 (GREEN, color index 5) is P2's group.
		"balls": [6],
		"positions": [
			Vector2(600, 340)
		],
		"cue_pos": Vector2(310, 340),
		"pocket_event_delay": 1.0,
		"pocket_event_interval": 0.2,
		"pocket_events": [
			{ "hole": 0, "color": 5 },
			{ "hole": 3, "color": 16 }
		]
	},
	"cutthroat_self_elimination": {
		# Tests (Cutthroat): the shooter (P1) clears their own group 1-5 ->
		# self_eliminated, the turn passes to P2 even though balls dropped;
		# P2 and P3 stay alive. Ball 8 is placed only so the table is not
		# physically empty. Color indices 0-4 = balls 1-5.
		"balls": [8],
		"positions": [
			Vector2(150, 120)
		],
		"cue_pos": Vector2(310, 340),
		"pocket_event_delay": 1.0,
		"pocket_event_interval": 0.2,
		"pocket_events": [
			{ "hole": 0, "color": 0 },
			{ "hole": 1, "color": 1 },
			{ "hole": 2, "color": 2 },
			{ "hole": 3, "color": 3 },
			{ "hole": 4, "color": 4 }
		]
	},
	"cutthroat_p3_wins": {
		# Tests (Cutthroat): eliminate P1 (balls 1-5) then P2 (balls 6-10,
		# including the 8 = BLACK, color index 7) -> P3 wins immediately with
		# balls 11-15 untouched. Color indices 0-9 = balls 1-10.
		"balls": [8],
		"positions": [
			Vector2(150, 120)
		],
		"cue_pos": Vector2(310, 340),
		"pocket_event_delay": 1.0,
		"pocket_event_interval": 0.2,
		"pocket_events": [
			{ "hole": 0, "color": 0 },
			{ "hole": 1, "color": 1 },
			{ "hole": 2, "color": 2 },
			{ "hole": 3, "color": 3 },
			{ "hole": 4, "color": 4 },
			{ "hole": 0, "color": 5 },
			{ "hole": 1, "color": 6 },
			{ "hole": 2, "color": 7 },
			{ "hole": 3, "color": 8 },
			{ "hole": 4, "color": 9 }
		]
	}
}

# Called when the node enters the scene tree for the first time.
func _ready():
	load_images()
	new_game()
	$Table/Pockets.body_entered.connect(potted_ball)

func _unhandled_input(event):
		
	if event.is_action_pressed("restart_game"):
		new_game()
		return
		
	if match_ended:
		return
		
	if event is InputEventKey and event.pressed:
		if event.keycode == KEY_1:
			GLOBALS.gamemode = "8ball"
			new_game()
		elif event.keycode == KEY_2:
			GLOBALS.gamemode = "9ball"
			new_game()
		elif event.keycode == KEY_3:
			GLOBALS.gamemode = "3ball"
			new_game()
		elif event.keycode == KEY_4:
			load_scenario("eight_ball_cue_ball_pocket_foul")
		elif event.keycode == KEY_5:
			load_scenario("eight_ball_wrong_first_hit")
		elif event.keycode == KEY_6:
			load_scenario("eight_ball_black_pocketed_early")
		elif event.keycode == KEY_7:
			load_scenario("eight_ball_legal_own_ball_pocketed")
		elif event.keycode == KEY_8:
			load_scenario("eight_ball_black_ball_win")
		elif event.keycode == KEY_9:
			load_scenario("cutthroat_scratch_foul")
		elif event.keycode == KEY_0:
			end_match()
			return
		elif event.keycode == KEY_MINUS:
			load_scenario("cutthroat_p3_wins")
		
	if event is InputEventKey and event.pressed:
		if event.keycode == KEY_C:
			GLOBALS.creative_mode = !GLOBALS.creative_mode
			print("Creative Mode: ", GLOBALS.creative_mode)
			if not GLOBALS.creative_mode:
				selected_ball = null
		elif event.keycode == KEY_B:
			respawn_last_pocketed()
				
	if GLOBALS.creative_mode and event is InputEventMouseButton and event.pressed:
		if event.button_index == MOUSE_BUTTON_LEFT:
			var mouse_pos = get_viewport().get_mouse_position()
			for b in get_tree().get_nodes_in_group("balls"):
				if b.get_node("Sprite2D").get_rect().has_point(b.to_local(mouse_pos)):
					selected_ball = b
					break


func load_images():
	for i in range(1, 17, 1):
		var filename = str("res://assets/ball_", i, ".png")
		var ball_image = load(filename)
		ball_images.append(ball_image)

func new_game():
	match_ended = false
	$Cue.set_input_enabled(true)
	cue_ball_potted = false
	clear_balls()
	generate_balls(GLOBALS.gamemode)
	reset_cue_ball()
	show_cue()
	get_tree().paused = false
	
func end_match() -> void:
	if match_ended:
		return
		
	match_ended = true
	taking_shot = false
	$Cue.set_input_enabled(false)
	hide_cue()
	
	print("SIMULATION: Match ended - shooting disabled")	

func clear_balls():
	get_tree().call_group("balls", "queue_free")
	for child in ball_list.get_children():
		child.queue_free()
	ball_status_map.clear()
	pocketed_history.clear()

# Loads a named Eight Ball test scenario with deterministic ball positions.
# To add a new scenario, add an entry to the SCENARIOS dictionary above.
func load_scenario(scenario_name: String):
	if not SCENARIOS.has(scenario_name):
		push_error("Unknown scenario: " + scenario_name)
		return

	cue_ball_potted = false
	clear_balls()

	var scenario = SCENARIOS[scenario_name]
	active_scenario_name = scenario_name

	for i in range(scenario["balls"].size()):
		var ball_num = scenario["balls"][i]
		var b = ball_scene.instantiate()
		add_child(b)
		b.position = scenario["positions"][i]
		b.get_node("Sprite2D").texture = ball_images[ball_num - 1]
		b.add_to_group("balls")

		var entry = ball_status.instantiate()
		ball_list.add_child(entry)
		entry.get_node("BallIcon").texture = ball_images[ball_num - 1]
		ball_status_map[b] = {
			"label": entry.get_node("Position"),
			"node": b,
			"color": ball_num - 1
		}

	# Place cue ball
	cue_ball = ball_scene.instantiate()
	add_child(cue_ball)
	cue_ball.position = scenario["cue_pos"]
	cue_ball.get_node("Sprite2D").texture = ball_images.back()
	taking_shot = false

	var entry = ball_status.instantiate()
	ball_list.add_child(entry)
	entry.get_node("BallIcon").texture = ball_images.back()
	ball_status_map[cue_ball] = {
		"label": entry.get_node("Position"),
		"node": cue_ball,
		"color": 16
	}

	show_cue()
	get_tree().paused = false
	print("Loaded Eight Ball scenario: ", scenario_name)

	if scenario.has("pocket_events"):
		call_deferred("_emit_scenario_pocket_events", scenario_name)

func _emit_scenario_pocket_events(scenario_name: String):
	var scenario = SCENARIOS[scenario_name]
	var delay = scenario.get("pocket_event_delay", 0.0)
	# Gap between consecutive pocket events. Scenarios that emit a sequence
	# (e.g. clearing a whole group before the black) set this so each event
	# lands in its own tracking frame instead of bursting in a single tick.
	var interval = scenario.get("pocket_event_interval", 0.0)
	if delay > 0.0:
		print("Scenario pocket event will be sent after ", delay, " seconds: ", scenario_name)
		await get_tree().create_timer(delay).timeout
		if active_scenario_name != scenario_name:
			return
	for i in range(scenario["pocket_events"].size()):
		var pocket_event = scenario["pocket_events"][i]
		if interval > 0.0 and i > 0:
			await get_tree().create_timer(interval).timeout
			if active_scenario_name != scenario_name:
				return
		point_event.emit(pocket_event["hole"], pocket_event["color"])
		print(
			"Scenario pocket event sent: ",
			scenario_name,
			" hole=",
			pocket_event["hole"],
			" color=",
			pocket_event["color"]
		)

func generate_balls(mode: String = "8ball"):
	var ball_radius = 19
	var ball_spacing = ball_radius * 2
	var start_pos = Vector2(890, 340)
	var ball_positions = []
	var balls = []
	
	if mode == "eightball" or mode == "8ball":
		var rows = 5
		for row in range(rows):
			for col in range(row + 1):
				var x = start_pos.x + row * ball_spacing * 0.866
				var y = start_pos.y + (col - row / 2.0) * ball_spacing
				ball_positions.append(Vector2(x, y))

		var fulls = [1,2,3,4,5,6,7]
		var stripes = [9,10,11,12,13,14,15]
		var eight_ball = 8

		fulls.shuffle()
		stripes.shuffle()

		var eight_index = 4
		var corner_indices = [10, 14]

		for i in range(15): balls.append(null)
		balls[eight_index] = eight_ball
		balls[corner_indices[0]] = fulls.pop_front()
		balls[corner_indices[1]] = stripes.pop_front()

		var remaining_indices = []
		for i in range(15):
			if balls[i] == null:
				remaining_indices.append(i)

		var remaining_balls = fulls + stripes
		remaining_balls.shuffle()
		for i in range(remaining_indices.size()):
			balls[remaining_indices[i]] = remaining_balls[i]

	elif mode == "nineball" or mode == "9ball":
		var layout = [1, 2, 3, 2, 1]
		var offset_x = 0
		for row in range(layout.size()):
			var num_balls = layout[row]
			var x = start_pos.x + row * ball_spacing * 0.866
			for i in range(num_balls):
				var y = start_pos.y + (i - (num_balls - 1) / 2.0) * ball_spacing
				ball_positions.append(Vector2(x, y))

		balls = [2,3,4,5,6,7,8]
		balls.shuffle()
		balls.insert(0, 1)
		balls.insert(4, 9)
		
	elif mode == "threeball" or mode == "3ball":
		ball_positions = [
			start_pos,
			start_pos + Vector2(ball_spacing * 0.866, -ball_spacing / 2),
			start_pos + Vector2(ball_spacing * 0.866, ball_spacing / 2)
		]
		balls = [1, 2, 3]
		balls.shuffle()
		
	elif mode == "cue_ball_scratch":
		ball_positions = [
			Vector2(600, 340)
		]
		balls = [1]

	elif mode == "wrong_ball_first":
		ball_positions = [
			Vector2(450, 340),
			Vector2(500, 340)
		]
		balls = [9, 1]

	elif mode == "black_ball_early":
		ball_positions = [
			Vector2(550, 340)
		]
		balls = [8]

	elif mode == "double_pocket":
		ball_positions = [
			Vector2(520, 320),
			Vector2(560, 360)
		]
		balls = [1, 2]

	else:
		push_error("Unknown game mode: " + mode)
		return
		
	for i in range(balls.size()):
		var b = ball_scene.instantiate()
		add_child(b)
		b.position = ball_positions[i]
		b.get_node("Sprite2D").texture = ball_images[balls[i] - 1]
		var entry = ball_status.instantiate()
		ball_list.add_child(entry)
		entry.get_node("BallIcon").texture = ball_images[balls[i] - 1]
		ball_status_map[b] = {
			"label": entry.get_node("Position"),
			"node": b,
			"color": balls[i] - 1
		}


func remove_cue_ball():
	var old_b = cue_ball
	remove_child(old_b)
	old_b.queue_free()
	

func reset_cue_ball():
	var keys_to_remove := []
	for key in ball_status_map.keys():
		if ball_status_map[key]["color"] == 16:
			keys_to_remove.append(key)
	
	for key in keys_to_remove:
		var label_node = ball_status_map[key]["label"]
		if label_node and label_node.get_parent():
			label_node.get_parent().queue_free()

		ball_status_map.erase(key)

	cue_ball = ball_scene.instantiate()
	add_child(cue_ball)
	cue_ball.position = START_POS
	cue_ball.get_node("Sprite2D").texture = ball_images.back()
	taking_shot = false

	var entry = ball_status.instantiate()
	ball_list.add_child(entry)
	entry.get_node("BallIcon").texture = ball_images.back()
	ball_status_map[cue_ball] = {
		"label": entry.get_node("Position"),
		"node": cue_ball,
		"color": 16
	}


func show_cue():
	$Cue.set_process(true)
	$Cue.position = cue_ball.position
	$PowerBar.position.x = cue_ball.position.x - (0.5 * $PowerBar.size.x)
	$PowerBar.position.y = cue_ball.position.y + $PowerBar.size.y
	$Cue.show()
	$PowerBar.show()

func hide_cue():
	$Cue.set_process(false)
	$Cue.hide()
	$PowerBar.hide()

func _process(_delta):
	update_ball_status()
	if not GLOBALS.creative_mode:
		var moving := false
		for b in get_tree().get_nodes_in_group("balls"):
			if (b.linear_velocity.length() > 0.0
			and b.linear_velocity.length() < MOVE_THRESHOLD):
				b.sleeping = true
			elif b.linear_velocity.length() >= MOVE_THRESHOLD:
				moving = true
		if not moving:
			if cue_ball_potted:
				reset_cue_ball()
				cue_ball_potted = false
			if not taking_shot:
				taking_shot = true
				show_cue()
		else:
			if taking_shot:
				taking_shot = false
				hide_cue()
		
	if GLOBALS.creative_mode and selected_ball:
		var move_amount = 1
		var min_pos = Vector2(90, 90)
		var max_pos = Vector2(1110, 600)
		var offset = Vector2.ZERO
		if Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT):
			var mouse_pos = get_viewport().get_mouse_position()
			var clamped_x = clamp(mouse_pos.x, min_pos.x, max_pos.x)
			var clamped_y = clamp(mouse_pos.y, min_pos.y, max_pos.y)
			var old_texture = selected_ball.get_node("Sprite2D").texture
			if old_texture.resource_path == "res://assets/ball_16.png":
				hide_cue()
				remove_cue_ball()
				cue_ball = ball_scene.instantiate()
				add_child(cue_ball)
				cue_ball.position = Vector2(clamped_x, clamped_y)
				cue_ball.get_node("Sprite2D").texture = ball_images.back()
				var old_status = ball_status_map[selected_ball]
				ball_status_map.erase(selected_ball)
				ball_status_map[cue_ball] = {
				"label": old_status["label"],
				"node": cue_ball,
				"color": old_status["color"],
				}
				selected_ball = cue_ball
				show_cue()
			else:
				var new_ball = ball_scene.instantiate()
				new_ball.position = Vector2(clamped_x, clamped_y)
				new_ball.get_node("Sprite2D").texture = old_texture
				add_child(new_ball)
				new_ball.add_to_group("balls")
				var old_status = ball_status_map[selected_ball]
				ball_status_map.erase(selected_ball)
				ball_status_map[new_ball] = {
				"label": old_status["label"],
				"node": new_ball,
				"color": old_status["color"],
				}
				selected_ball.queue_free()
				selected_ball = new_ball

		if Input.is_action_pressed("ui_left"):
			offset.x -= move_amount
		if Input.is_action_pressed("ui_right"):
			offset.x += move_amount
		if Input.is_action_pressed("ui_up"):
			offset.y -= move_amount
		if Input.is_action_pressed("ui_down"):
			offset.y += move_amount
			
		if offset != Vector2.ZERO:
			var old_texture = selected_ball.get_node("Sprite2D").texture
			var new_pos = selected_ball.position + offset
			var clamped_x = clamp(new_pos.x, min_pos.x, max_pos.x)
			var clamped_y = clamp(new_pos.y, min_pos.y, max_pos.y)
			
			if old_texture.resource_path == "res://assets/ball_16.png":
				hide_cue()
				remove_cue_ball()
				cue_ball = ball_scene.instantiate()
				add_child(cue_ball)
				cue_ball.position = Vector2(clamped_x, clamped_y)
				cue_ball.get_node("Sprite2D").texture = ball_images.back()
				var old_status = ball_status_map[selected_ball]
				ball_status_map.erase(selected_ball)
				ball_status_map[cue_ball] = {
				"label": old_status["label"],
				"node": cue_ball,
				"color": old_status["color"],
				}
				selected_ball = cue_ball
				show_cue()
			else: 
				var new_ball = ball_scene.instantiate()
				new_ball.position = Vector2(clamped_x, clamped_y)
				new_ball.get_node("Sprite2D").texture = old_texture
				add_child(new_ball)
				new_ball.add_to_group("balls")
				var old_status = ball_status_map[selected_ball]
				ball_status_map.erase(selected_ball)
				ball_status_map[new_ball] = {
				"label": old_status["label"],
				"node": new_ball,
				"color": old_status["color"],
				}
				selected_ball.queue_free()
				selected_ball = new_ball


func _on_cue_shoot(power):
	if match_ended:
		return
	cue_ball.apply_central_impulse(power)

func potted_ball(body):
	if not ball_status_map.has(body):
		return

	var coords : Vector2 = norm_coords(body.global_position)
	var hole = get_potted_hole(coords[0], coords[1])
	if hole == -1:
		return
	
	if not ball_status_map.has(body):
		push_warning("Pocketed body missing from ball_status_map: " + str(body.name))
		return

	var color = ball_status_map[body]["color"]
	point_event.emit(hole, color)
	
	if GLOBALS.gamemode == "8ball" and int(color) == 7:
		print("SIMULATION: Black ball pocketed in 8-ball mode")
		end_match()
		
	if body == cue_ball:
		cue_ball_potted = true
		body.queue_free()
	elif ball_status_map.has(body):
		ball_status_map[body]["label"].text = "X: -\nY: -"
		# Overwrite, don't append: only the newest pot is undoable (see the
		# pocketed_history declaration for why).
		pocketed_history = [color]
		body.queue_free()

		
# The rack apex from generate_balls - the sim's foot spot.
const FOOT_SPOT := Vector2(890, 340)


# B key: bring the most recently pocketed object ball back onto the table at
# the foot spot (official spotting position). Limited to ONE ball - only the
# last pot is undoable, and only once; further presses are no-ops until the
# next ball falls. The respawned ball is in the "balls" group, so DataSender
# transmits it again automatically and the game side re-tracks it without
# further work.
func respawn_last_pocketed() -> void:
	if pocketed_history.is_empty():
		print("SIMULATION: no pocketed ball to spot back (only the most recent pot can be undone, once).")
		return
	var color: int = pocketed_history.pop_back()
	var b = ball_scene.instantiate()
	add_child(b)
	b.position = _free_spot_position()
	b.get_node("Sprite2D").texture = ball_images[color]
	b.add_to_group("balls")
	# Re-attach the status row potted_ball left behind (same transfer creative
	# mode does when it re-instantiates a dragged ball). Fallback: fresh row.
	var stale_key = null
	for key in ball_status_map.keys():
		if ball_status_map[key]["color"] == color and not is_instance_valid(ball_status_map[key]["node"]):
			stale_key = key
			break
	if stale_key != null:
		var old_status = ball_status_map[stale_key]
		ball_status_map.erase(stale_key)
		ball_status_map[b] = {"label": old_status["label"], "node": b, "color": color}
	else:
		var entry = ball_status.instantiate()
		ball_list.add_child(entry)
		entry.get_node("BallIcon").texture = ball_images[color]
		ball_status_map[b] = {"label": entry.get_node("Position"), "node": b, "color": color}
	print("SIMULATION: ball ", color + 1, " spotted back at ", b.position)


# Foot spot if free, else step toward the foot rail (official spotting walks
# the line below the spot); one step the other way as a last resort.
func _free_spot_position() -> Vector2:
	var step := 40.0
	for i in range(6):
		var candidate := FOOT_SPOT + Vector2(step * i, 0.0)
		if _spot_is_free(candidate, step):
			return candidate
	return FOOT_SPOT - Vector2(step, 0.0)


func _spot_is_free(candidate: Vector2, radius: float) -> bool:
	for other in get_tree().get_nodes_in_group("balls"):
		if is_instance_valid(other) and other.global_position.distance_to(candidate) < radius:
			return false
	return true


# Normalized centers of the six pockets, canonical numbering (0=top-right,
# 1=top-mid, 2=top-left, 3=bottom-right, 4=bottom-mid, 5=bottom-left)
const POCKET_CENTERS := {
	0: Vector2(1.0, 0.0),
	1: Vector2(0.5, 0.0),
	2: Vector2(0.0, 0.0),
	3: Vector2(1.0, 1.0),
	4: Vector2(0.5, 1.0),
	5: Vector2(0.0, 1.0),
}
# A pocket trigger is always near one of the six centers; anything farther
# than this (normalized) is not a plausible pocket entry and keeps the old
# -1 "no pocket" guard behavior.
const POCKET_SNAP_RADIUS := 0.15


# Nearest-pocket classification. The old hard threshold bands (corner only
# when x>0.98 && y<0.02, else the y<0.02 band -> top-middle) misclassified
# corner entries as the adjacent middle pocket whenever the pocket area
# triggered a pixel early (seen live 2026-07-15: balls entering top-right
# reported as pocket 1 - fatal for One Pocket, where pocket identity decides
# who scores).
func get_potted_hole(x, y):
	var pos := Vector2(x, y)
	var best_hole := -1
	var best_dist := POCKET_SNAP_RADIUS
	for hole in POCKET_CENTERS:
		var dist: float = POCKET_CENTERS[hole].distance_to(pos)
		if dist < best_dist:
			best_dist = dist
			best_hole = hole
	return best_hole

func norm_coords(glob_pos):
	var field_origin = field_coordinates.global_position
	var field_size = field_coordinates.size
	var relative_pos = glob_pos - field_origin
	
	var norm_x = clamp(relative_pos.x / field_size.x, 0.0, 1.0)
	var norm_y = clamp(relative_pos.y / field_size.y, 0.0, 1.0)
	var coords = Vector2(norm_x, norm_y)
	return coords

func update_ball_status():
	for ball_entry in ball_status_map.values():
		var ball = ball_entry["node"]
		var label = ball_entry["label"]

		if not is_instance_valid(ball):
			label.text = "X: -\nY: -"
		else:
			var pos = ball.global_position
			var coords = norm_coords(pos)
			label.text = "X: %.2f\nY: %.2f" % [coords[0], coords[1]]
