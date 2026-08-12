extends Node

# reference to calculate usable coordiantes
@onready var table = get_parent().get_node("Table")
@onready var field_coordinates = table.get_node("Helpers/FieldCoordinates")

var mqtt = null
var udp := PacketPeerUDP.new()
var target_ip := "127.0.0.1"
var target_port := 5005

var send_rate := 60  # Nachrichten pro Sekunde (Hz)
var use_udp := true   # Wechsle hier zwischen MQTT (false) und UDP (true)
# WARNUNG!!! 
# MQTT kann nur mit einer maximalen Datenrate von 6 Hz senden 
# WARNUNG!!!

const MyProto = preload("res://proto_tracking_proc.gd")
# Pocket-event color encoding. MUST stay in sync with
# Game_2.0/Gameboard/DataReceiver.gd : BALL_COLOR_MAP_POCKET_EV — the game reads the
# ballColor string straight from the pocket event without remapping it.
# main.gd emits the ball's index in this same space (ball_num - 1; cue ball = 16).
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

# Canonical pocket numbering, shared by the camera (Camera_Tracking config.h)
# and this simulation's physics (main.gd get_potted_hole); see
# docs/Tracking-to-Game-Data-Contract.md. These labels are debug-print only -
# they used to be mirrored left/right against what get_potted_hole actually
# emits, which is why the old data-contract doc believed the two senders
# disagreed on numbering.
const POCKET_NAME_MAP = {
	0: "top_right",
	1: "top_middle",
	2: "top_left",
	3: "bottom_right",
	4: "bottom_middle",
	5: "bottom_left"
}

func _ready():
	var send_interval = 1.0 / send_rate
	
	if not use_udp:
		mqtt = $MQTT
		mqtt.client_id = "s%d" % randi()
		mqtt.connect_to_broker("tcp://localhost:1883")
	else:
		udp.set_dest_address(target_ip, target_port)

	var timer := Timer.new()
	timer.wait_time = send_interval
	timer.autostart = true
	timer.one_shot = false
	timer.connect("timeout", Callable(self, "send_ball_positions"))
	add_child(timer)

func send_ball_positions():
	var field_origin = field_coordinates.global_position
	var field_size = field_coordinates.size

	var array_ball = []

	for b in get_tree().get_nodes_in_group("balls"):
		var texture: Texture2D = b.get_node("Sprite2D").texture
		var ball_name := texture.resource_path.get_file().get_basename()
		var ball_data := get_ball_data(ball_name)

		var relative_pos = b.position - field_origin
		var norm_x = clamp(relative_pos.x / field_size.x, 0.0, 1.0)
		var norm_y = clamp(relative_pos.y / field_size.y, 0.0, 1.0)

		# Mirror the camera's wire format: color + type as separate fields.
		array_ball.append({"ballColor": ball_data["color"], "ballType": ball_data["type"], "x": norm_x, "y": norm_y})

	var frame = {
		"moving": false,
		"balls": array_ball
	}

	var json_frame = JSON.stringify(frame)
	var binary_data = json_frame.to_utf8_buffer()

	if use_udp:
		udp.put_packet(binary_data)
	else:
		mqtt.publish("tracking", binary_data, false, 0)

func get_ball_data(ball_name: String) -> Dictionary:
	# Replicate the camera's vocabulary: base color capitalized + separate type.
	# White and black report "Unknown" as type, exactly like the camera does.
	# The DataReceiver is the single place that folds type into the color name.
	match ball_name:
		"ball_1": return {"color": "Yellow", "type": "Solid"}
		"ball_2": return {"color": "Blue", "type": "Solid"}
		"ball_3": return {"color": "Red", "type": "Solid"}
		"ball_4": return {"color": "Purple", "type": "Solid"}
		"ball_5": return {"color": "Orange", "type": "Solid"}
		"ball_6": return {"color": "Green", "type": "Solid"}
		"ball_7": return {"color": "Maroon", "type": "Solid"}
		"ball_8": return {"color": "Black", "type": "Unknown"}
		"ball_9": return {"color": "Yellow", "type": "Striped"}
		"ball_10": return {"color": "Blue", "type": "Striped"}
		"ball_11": return {"color": "Red", "type": "Striped"}
		"ball_12": return {"color": "Purple", "type": "Striped"}
		"ball_13": return {"color": "Orange", "type": "Striped"}
		"ball_14": return {"color": "Green", "type": "Striped"}
		"ball_15": return {"color": "Maroon", "type": "Striped"}
		"ball_16": return {"color": "White", "type": "Unknown"}
		_: return {"color": "Unknown", "type": "Unknown"}

func get_color_name(color_int: int) -> String:
	return BALL_COLOR_MAP_POCKET_EV.get(color_int, "UNKNOWN")

func _on_main_point_event(hole, color) -> void:
	if hole < 0 or hole > 5:
		push_warning("Invalid pocket value: " + str(hole))
	if color < 0 or color > 16:
		push_warning("Invalid color value: " + str(color))


	var pocket_name = POCKET_NAME_MAP.get(hole, "unknown")
	
	print("Pocket event sent: ")
	print("Ball color: ", get_color_name(color))
	print("Pocket ID: ", hole)
	print("Pocket name: ", pocket_name)
	print("Time stamp: ", Time.get_datetime_string_from_system())
	
	var pocket_event = {"pocketEvents": [{"ballColor":get_color_name(color), "pocket": hole}]}
	
	#Keep existing integer pocket ID unchanged
	
	var json_frame = JSON.stringify(pocket_event)
	var binary_data = json_frame.to_utf8_buffer()

	if use_udp:
		udp.put_packet(binary_data)
	else:
		mqtt.publish("tracking", binary_data, false, 0)
