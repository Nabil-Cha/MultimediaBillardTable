extends Control

# Cutthroat HUD: three fixed player columns (join order = ball groups
# 1-5 / 6-10 / 11-15). A pocketed ball is shown in the OWNER's tray (whose
# group lost the ball), not the shooter's - that is the natural Cutthroat
# reading. Remaining counts come from the CutthroatRuleHandler snapshot
# (cutthroat_balls_updated), so duplicate pocket events can't double-count.

const BALLS_PER_GROUP := 5

const COLOR_BLUE = Color("006ba8")
const COLOR_WHITE = Color("ffffff")
const COLOR_DIMMED = Color(0.5, 0.5, 0.5)

# Same number/filename mapping as helper-screen.gd (full 15-ball map).
const BALL_MAP = {
	"WHITE": [0, "white"],
	"YELLOW": [1, "yellow"],
	"BLUE": [2, "blue"],
	"RED": [3, "red"],
	"PURPLE": [4, "purple"],
	"ORANGE": [5, "orange"],
	"GREEN": [6, "green"],
	"MAROON": [7, "maroon"],
	"BLACK": [8, "black"],
	"YELLOW_STRIPE": [9, "yellow"],
	"BLUE_STRIPE": [10, "blue"],
	"RED_STRIPE": [11, "red"],
	"PURPLE_STRIPE": [12, "purple"],
	"ORANGE_STRIPE": [13, "orange"],
	"GREEN_STRIPE": [14, "green"],
	"MAROON_STRIPE": [15, "maroon"]
}

@onready var columns = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer3,
]
@onready var name_labels = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/Player1,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/Player2,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer3/VBoxContainer/Player3,
]
@onready var remaining_labels = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/P1_Remaining,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/P2_Remaining,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer3/VBoxContainer/P3_Remaining,
]
@onready var eliminated_labels = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/P1_Eliminated,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/P2_Eliminated,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer3/VBoxContainer/P3_Eliminated,
]
@onready var ball_trays = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/P1_Balls,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/P2_Balls,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer3/VBoxContainer/P3_Balls,
]

@onready var time_label = $MarginContainer/Panel/VBoxContainer/Time
@onready var turns_label = $MarginContainer/Panel/VBoxContainer/Turns

@onready var gameend_popup = $GameEnd_PopUp
@onready var message_label = $GameEnd_PopUp/VBoxContainer/WinnerLabel

@onready var button_toggle_balls = $MarginContainer/Panel/VBoxContainer/footer/Button_ToggleBalls

var current_player := ""
var turns_counter := 0
var elapsed_time := 0.0
var ball_images := {}


func _ready():
	SignalBus.activePlayer_changed.connect(_on_turn_switched)
	SignalBus.display_pottedball.connect(_on_potted)
	SignalBus.player_won.connect(_on_win)
	SignalBus.player_eliminated.connect(_on_player_eliminated)
	SignalBus.cutthroat_balls_updated.connect(_on_balls_updated)
	name_labels[0].text = PlayerNames.player_one_name
	name_labels[1].text = PlayerNames.player_two_name
	name_labels[2].text = PlayerNames.player_three_name
	turns_counter = 0
	turns_label.text = "Turns: " + str(turns_counter)
	load_images()
	_init_toggle_balls_button()


# Called every frame. 'delta' is the elapsed time since the previous frame.
func _process(delta):
	elapsed_time += delta
	time_label.text = "Time : " + format_time(elapsed_time)


# Ball color -> owning group/player column: 1-5 -> 0, 6-10 -> 1, 11-15 -> 2.
func _group_for_color(ball_color: String) -> int:
	if not BALL_MAP.has(ball_color):
		return -1
	var number: int = BALL_MAP[ball_color][0]
	if number < 1 or number > 15:
		return -1
	return floori((number - 1) / float(BALLS_PER_GROUP))


func _on_potted(potted_ball):
	var color: String = potted_ball.ballColor
	if color == "WHITE":
		return # a scratch belongs to nobody's tray

	var group = _group_for_color(color)
	var filename = get_ball_filename_from_color(color)
	if group < 0 or not ball_images.has(filename):
		print("Bild nicht gefunden für: ", filename)
		return

	var texture_rect = TextureRect.new()
	texture_rect.texture = ball_images[filename]
	texture_rect.stretch_mode = TextureRect.STRETCH_SCALE
	texture_rect.expand_mode = TextureRect.EXPAND_FIT_WIDTH
	texture_rect.z_index = 1
	ball_trays[group].add_child(texture_rect)


func _on_balls_updated(remaining: Array) -> void:
	for i in range(mini(remaining.size(), remaining_labels.size())):
		remaining_labels[i].text = "Balls: %d" % remaining[i]


func _on_turn_switched(cp):
	current_player = cp
	for i in range(name_labels.size()):
		if name_labels[i].text.to_lower() == current_player.to_lower():
			name_labels[i].add_theme_color_override("font_color", COLOR_BLUE)
		else:
			name_labels[i].add_theme_color_override("font_color", COLOR_WHITE)
	turns_counter = turns_counter + 1
	turns_label.text = "Turns: " + str(turns_counter)


func _on_player_eliminated(player: String) -> void:
	for i in range(name_labels.size()):
		if name_labels[i].text.to_lower() == player.to_lower():
			eliminated_labels[i].visible = true
			columns[i].modulate = COLOR_DIMMED


func _on_win(player: String):
	get_tree().paused = true
	$ModalBlocker.show()
	gameend_popup.show()
	message_label.text = "🎉 " + player + " hat gewonnen!"
	gameend_popup.popup_centered()


func load_images():
	var dir = DirAccess.open("res://Textures//ball_assets")
	if dir:
		dir.list_dir_begin()
		var file_name = dir.get_next()
		while file_name != "":
			if not dir.current_is_dir() and file_name.ends_with(".png"):
				var path = "res://Textures//ball_assets/" + file_name
				var ball_image = load(path)
				ball_images[file_name] = ball_image
			file_name = dir.get_next()
		dir.list_dir_end()
	else:
		print("Ordner konnte nicht geöffnet werden")


func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	for child in subviewport.get_children():
		child.queue_free()
	var new_scene = load(scene_path).instantiate()
	subviewport.add_child(new_scene)


func _on_button_pressed() -> void:
	current_player = ""
	turns_counter = 0
	change_subviewport_content("res://ui-skeleton/player-selection.tscn")


func format_time(seconds: float) -> String:
	var total_seconds = int(seconds)
	var hours = total_seconds / 3600
	var minutes = (total_seconds % 3600) / 60
	var secs = total_seconds % 60
	var hundredths = int((seconds - total_seconds) * 100)
	return "%02d:%02d:%02d:%02d" % [hours, minutes, secs, hundredths]


func _on_button_hide_pressed() -> void:
	var interface = get_tree().get_root().get_node("/root/Pool/StartSubViewport/MenuWindowScene")
	interface.visible = false


# Kugeln.visible is the single source of truth for the projected-ball layer;
# the label also follows keyboard toggles (H) via visibility_changed.
func _init_toggle_balls_button() -> void:
	var kugeln = get_node_or_null("/root/Pool/Kugeln")
	if kugeln != null:
		kugeln.visibility_changed.connect(_update_toggle_balls_label)
	_update_toggle_balls_label()


func _on_button_toggle_balls_pressed() -> void:
	Gameboard.toggle_balls_visibility()


# "Reset Dataflow" footer button: same flow as the R key. The Gameboard
# autoload owns the restart and the helper-screen reload; this scene -
# including this button - is replaced by a fresh instance, so nothing here
# needs cleanup.
func _on_button_reset_data_flow_pressed() -> void:
	Gameboard._request_data_flow_reset()


func _update_toggle_balls_label() -> void:
	button_toggle_balls.text = "Hide balls" if Gameboard.are_balls_visible() else "Show balls"


func get_ball_filename_from_color(ball_color: String) -> String:
	if BALL_MAP.has(ball_color):
		var data = BALL_MAP[ball_color]
		return str(data[0]) + "_" + data[1] + ".png"

	return "unknown"


func _on_quit_button_pressed() -> void:
	get_tree().quit()


func _on_restart_button_pressed() -> void:
	get_tree().paused = false
	$ModalBlocker.hide()
	gameend_popup.hide()
	get_tree().change_scene_to_file("res://Gameboard/Main.tscn")


func _on_back_to_menu_button_pressed() -> void:
	get_tree().paused = false
	$ModalBlocker.hide()
	gameend_popup.hide()
	change_subviewport_content("res://ui-skeleton/player-selection.tscn")
