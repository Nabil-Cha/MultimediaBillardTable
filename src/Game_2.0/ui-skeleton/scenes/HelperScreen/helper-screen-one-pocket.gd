extends Control

# One Pocket HUD: two player columns (join order = pocket assignment from
# OnePocketRuleHandler.TARGET_POCKETS) plus a middle tray for dead balls
# (neutral pockets). Scores come from the handler snapshot
# (one_pocket_state_updated), so duplicate pocket events can't double-count;
# the trays are driven by display_pottedball and routed by the event's
# pocket id. Unlike the Cutthroat HUD this one also handles player_draw:
# a table cleared at equal scores is a draw (see OnePocketRuleHandler).

const COLOR_BLUE = Color("006ba8")
const COLOR_WHITE = Color("ffffff")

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

@onready var name_labels = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/Player1,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/Player2,
]
@onready var pocket_labels = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/P1_Pocket,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/P2_Pocket,
]
@onready var score_labels = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/P1_Score,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/P2_Score,
]
@onready var ball_trays = [
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/VBoxContainer/P1_Balls,
	$MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/VBoxContainer/P2_Balls,
]
@onready var dead_tray = $MarginContainer/Panel/VBoxContainer/PlayerRow/DeadPanel/VBoxContainer/Dead_Balls

@onready var time_label = $MarginContainer/Panel/VBoxContainer/Time
@onready var turns_label = $MarginContainer/Panel/VBoxContainer/Turns

@onready var gameend_popup = $GameEnd_PopUp
@onready var message_label = $GameEnd_PopUp/VBoxContainer/WinnerLabel

@onready var button_toggle_balls = $MarginContainer/Panel/VBoxContainer/footer/Button_ToggleBalls

var current_player := ""
var turns_counter := 0
var elapsed_time := 0.0
var ball_images := {}

# Last snapshot from the handler; defaults keep the HUD sane if a pocket
# event arrives before the first one_pocket_state_updated.
var target_pockets: Array = OnePocketRuleHandler.TARGET_POCKETS.duplicate()


func _ready():
	SignalBus.activePlayer_changed.connect(_on_turn_switched)
	SignalBus.display_pottedball.connect(_on_potted)
	SignalBus.player_won.connect(_on_win)
	SignalBus.player_draw.connect(_on_draw)
	SignalBus.one_pocket_state_updated.connect(_on_state_updated)
	name_labels[0].text = PlayerNames.player_one_name
	name_labels[1].text = PlayerNames.player_two_name
	turns_counter = 0
	turns_label.text = "Turns: " + str(turns_counter)
	_on_state_updated([0, 0], target_pockets)
	load_images()
	_init_toggle_balls_button()


# Called every frame. 'delta' is the elapsed time since the previous frame.
func _process(delta):
	elapsed_time += delta
	time_label.text = "Time : " + format_time(elapsed_time)


func _on_state_updated(scores: Array, pockets: Array) -> void:
	target_pockets = pockets.duplicate()
	for i in range(name_labels.size()):
		if i < pockets.size():
			pocket_labels[i].text = "Pocket: " + str(OnePocketRuleHandler.POCKET_NAMES.get(pockets[i], pockets[i]))
		if i < scores.size():
			score_labels[i].text = "Score: %d / %d" % [scores[i], OnePocketRuleHandler.WINNING_SCORE]


func _on_potted(potted_ball):
	var color: String = potted_ball.ballColor
	if color == "WHITE":
		return # a scratch belongs to nobody's tray

	var filename = get_ball_filename_from_color(color)
	if not ball_images.has(filename):
		print("Bild nicht gefunden für: ", filename)
		return

	var texture_rect = TextureRect.new()
	texture_rect.texture = ball_images[filename]
	texture_rect.stretch_mode = TextureRect.STRETCH_SCALE
	texture_rect.expand_mode = TextureRect.EXPAND_FIT_WIDTH
	texture_rect.z_index = 1

	# Route by pocket id: a target pocket's tray belongs to the pocket's owner
	# (that is who the point went to), anything else is a dead ball.
	# ("owner" itself would shadow Node.owner.)
	var tray_owner = target_pockets.find(int(potted_ball.get("pocket", -1)))
	if tray_owner >= 0 and tray_owner < ball_trays.size():
		ball_trays[tray_owner].add_child(texture_rect)
	else:
		dead_tray.add_child(texture_rect)


func _on_turn_switched(cp):
	current_player = cp
	for i in range(name_labels.size()):
		if name_labels[i].text.to_lower() == current_player.to_lower():
			name_labels[i].add_theme_color_override("font_color", COLOR_BLUE)
		else:
			name_labels[i].add_theme_color_override("font_color", COLOR_WHITE)
	turns_counter = turns_counter + 1
	turns_label.text = "Turns: " + str(turns_counter)


func _on_win(player: String):
	get_tree().paused = true
	$ModalBlocker.show()
	gameend_popup.show()
	message_label.text = "🎉 " + player + " hat gewonnen!"
	gameend_popup.popup_centered()


func _on_draw(score: int):
	get_tree().paused = true
	$ModalBlocker.show()
	gameend_popup.show()
	message_label.text = "Unentschieden bei " + str(score) + " Punkten!"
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
