extends Control

@onready var nameLabel1 = $MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/Player1
@onready var nameLabel2 = $MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/Player2
@onready var yourTurnLabel = $MarginContainer/Panel/VBoxContainer/PlayerRow/PlayerSpacer/YourTurn_Label

@onready var p1Balls = $MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/Player1/P1_Balls
@onready var p2Balls = $MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/Player2/P2_Balls
@onready var p1Color = $MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer/Player1/P1_Color
@onready var p2Color = $MarginContainer/Panel/VBoxContainer/PlayerRow/PanelContainer2/Player2/P2_Color

@onready var time_label = $MarginContainer/Panel/VBoxContainer/Time
@onready var turns_label = $MarginContainer/Panel/VBoxContainer/Turns

@onready var gameend_popup = $GameEnd_PopUp
@onready var message_label = $GameEnd_PopUp/VBoxContainer/WinnerLabel
@onready var finalscore_label = $GameEnd_PopUp/VBoxContainer/FinalScoreLabel
@onready var ball_in_hand_popup = $BallInHand_PopUp
@onready var ball_in_hand_message = $BallInHand_PopUp/VBoxContainer/MessageLabel

@onready var p1Score = $MarginContainer/Panel/VBoxContainer/ScoreRow/ScoreP1
@onready var p2Score = $MarginContainer/Panel/VBoxContainer/ScoreRow/ScoreP2

@onready var referee = get_tree().get_first_node_in_group("Referee")

@onready var button_toggle_balls = $MarginContainer/Panel/VBoxContainer/footer/Button_ToggleBalls

var current_player := ""
var turns_counter := 0

var player1Color := ""
var player2Color := ""

# send_final_score's last broadcast value - tracked so _on_win can tell
# whether calculate_score() already gave a real number (Eight-Ball) or the
# negative "not applicable" sentinel (Rotation, Nine-Ball) that needs a
# fallback to the player's actual running score instead.
var _last_final_score: int = -1
var _ball_in_hand_player: String = ""

const COLOR_BLUE = Color("006ba8")
const COLOR_WHITE = Color("ffffff")

var elapsed_time := 0.0  # Sekunden

var ball_images := {}

func _ready():
	#display_pottedball.emit(pocketevents)
	SignalBus.activePlayer_changed.connect(_on_turn_switched)
	SignalBus.display_pottedball.connect(_on_potted)
	SignalBus.player_color.connect(_on_color)
	SignalBus.player_won.connect(_on_win)
	SignalBus.player_lost.connect(_on_lost)
	SignalBus.player_draw.connect(_on_draw)
	SignalBus.send_turn_score.connect(_on_turn_score)
	SignalBus.send_final_score.connect(_on_final_score)
	SignalBus.foul_committed.connect(_on_foul_committed)
	nameLabel1.text = PlayerNames.player_one_name
	nameLabel2.text = PlayerNames.player_two_name
	turns_counter = 0
	turns_label.text = "Turns: " + str(turns_counter)
	load_images()
	#display_test_images()
	# game_start() emits activePlayer_changed before this Helper Screen is
	# instantiated, so the initial signal is normally missed. Read the source of
	# truth once on startup; later changes continue to arrive through the signal.
	var initial_player: String = String(nameLabel1.text)
	if Gamemanager.active_player != null:
		initial_player = Gamemanager.active_player.name
	_apply_turn_indicator(initial_player)
	_init_toggle_balls_button()

	
# Called every frame. 'delta' is the elapsed time since the previous frame.
func _process(delta):
	elapsed_time += delta
	time_label.text = "Time : " + format_time(elapsed_time)

	# SignalBus normally updates this immediately. Keep the authoritative
	# Gamemanager state as a fallback because this screen is instantiated after
	# game_start() and can also miss a turn signal during scene replacement.
	# This only repairs the visual indicator; it deliberately does not increment
	# turns_counter (the signal handler owns that exactly once).
	_sync_active_player_indicator()

	# Rotation's real score is the running point total on each Player node -
	# _on_turn_score below reflects Eight-Ball's combo-bonus formula instead,
	# which is meaningless here, so drive the labels directly for this mode.
	if referee != null and referee.ruleset_name == "Rotation":
		p1Score.text = "Score: " + str(_score_for_name(nameLabel1.text))
		p2Score.text = "Score: " + str(_score_for_name(nameLabel2.text))


func _sync_active_player_indicator() -> void:
	if Gamemanager.active_player == null:
		return
	var authoritative_name: String = String(Gamemanager.active_player.name)
	if current_player.strip_edges().to_lower() == authoritative_name.strip_edges().to_lower():
		return
	print("[UI] Resyncing turn indicator from '", current_player,
		"' to Gamemanager.active_player='", authoritative_name, "'")
	_apply_turn_indicator(authoritative_name)

func _score_for_name(player_name: String) -> int:
	if Gamemanager.active_player != null and Gamemanager.active_player.name.to_lower() == player_name.to_lower():
		return Gamemanager.active_player.score
	for player in Gamemanager.players:
		if player.name.to_lower() == player_name.to_lower():
			return player.score
	return 0

func _on_potted(potted_ball):
	var filename = get_ball_filename_from_color(potted_ball.ballColor)
	var color = potted_ball.ballColor
	if not ball_images.has(filename):
		print("Image not found: ", filename)
		return
	
	var ball_texture = ball_images[filename]
	var texture_rect = TextureRect.new()
	texture_rect.texture = ball_texture
	texture_rect.stretch_mode = TextureRect.STRETCH_SCALE
	texture_rect.expand_mode = TextureRect.EXPAND_FIT_WIDTH
	texture_rect.z_index = 1

	# Whoever should get credit for this pot - the shooter on a legal shot,
	# or the opponent on a foul. Set by Referee.compare() once the turn's
	# outcome is known.
	var credited: String = potted_ball.creditPlayer
	
	if color == "BLACK":
		if credited.to_lower() == nameLabel1.text.to_lower():
			p1Balls.add_child(texture_rect)
		elif credited.to_lower() == nameLabel2.text.to_lower():
			p2Balls.add_child(texture_rect)
		return  
			
	var is_striped = potted_ball.ballColor.ends_with("_STRIPE")
	var ball_type = "STRIPED" if is_striped else "FULL"

	# Modes without FULL/STRIPED group assignment (Rotation) never set
	# player1Color/player2Color, so the group-matching branch below would
	# always take its "else" and put every ball in the wrong player's tray.
	# Fall back to crediting whoever potted it.
	if player1Color == "" and player2Color == "":
		if credited.to_lower() == nameLabel1.text.to_lower():
			p1Balls.add_child(texture_rect)
		else:
			p2Balls.add_child(texture_rect)
		return

	if credited.to_lower() == nameLabel1.text.to_lower():
		if player1Color == ball_type:
			p1Balls.add_child(texture_rect)
		else:
			p2Balls.add_child(texture_rect)
	elif credited.to_lower() == nameLabel2.text.to_lower():
		if player2Color == ball_type:
			p2Balls.add_child(texture_rect)
		else:
			p1Balls.add_child(texture_rect)
	
func _on_turn_switched(cp):
	_apply_turn_indicator(cp)
	turns_counter = turns_counter + 1
	turns_label.text = "Turns: " + str(turns_counter)


func _apply_turn_indicator(cp: String) -> void:
	current_player = cp
	if current_player.to_lower() == nameLabel1.text.to_lower():
		yourTurnLabel.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
		# White is the brighter color in this theme, so use it for the active
		# player. The previous blue-active/white-inactive pairing made the wrong
		# player look highlighted even though the turn label was correctly placed.
		nameLabel1.add_theme_color_override("font_color", COLOR_WHITE)
		nameLabel2.add_theme_color_override("font_color", COLOR_BLUE)
	elif current_player.to_lower() == nameLabel2.text.to_lower():
		yourTurnLabel.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
		nameLabel1.add_theme_color_override("font_color", COLOR_BLUE)
		nameLabel2.add_theme_color_override("font_color", COLOR_WHITE)
	
func _on_turn_score(score : int) -> void:
	if current_player.to_lower() == nameLabel1.text.to_lower():
		p1Score.text = "Score: " + str(score)
	elif current_player.to_lower() == nameLabel2.text.to_lower():
		p2Score.text = "Score: " + str(score)
		
func _on_final_score(final_score : int) -> void:
	_last_final_score = final_score
	if final_score < 0:
		return
	finalscore_label.text = "Final Score: " + str(final_score)


func _on_foul_committed(foul: Dictionary) -> void:
	if not bool(foul.get("ball_in_hand", false)):
		return
	_ball_in_hand_player = String(foul.get("beneficiary", ""))
	if _ball_in_hand_player.is_empty():
		push_warning("Helper Screen: ball-in-hand foul has no beneficiary.")
		return
	ball_in_hand_message.text = (
		"Ball in hand for %s\n\nPlace the cue ball anywhere on the table.\n"
		+ "Wait until it is stationary, then press Ready."
	) % _ball_in_hand_player
	$ModalBlocker.show()
	ball_in_hand_popup.popup_centered()
	ball_in_hand_popup.move_to_foreground()
	ball_in_hand_popup.grab_focus()
	ball_in_hand_popup.request_attention()


func _on_ball_in_hand_ready_pressed() -> void:
	if _ball_in_hand_player.is_empty():
		return
	var confirmed_player := _ball_in_hand_player
	_ball_in_hand_player = ""
	ball_in_hand_popup.hide()
	$ModalBlocker.hide()
	SignalBus.ball_in_hand_confirmed.emit(confirmed_player)
		
	
func _on_color(player: String, color: String):
	var t_full = load("res://Textures/helper_icons/solids.png")
	var t_striped = load("res://Textures/helper_icons/striped.png")

	var player_texture = t_full if color == "FULL" else t_striped
	var other_texture = t_striped if color == "FULL" else t_full
	
	var player_color_string = color
	var other_color_string = "STRIPED" if color == "FULL" else "FULL"
	
	var player_icon = TextureRect.new()
	player_icon.texture = player_texture
	player_icon.stretch_mode = TextureRect.STRETCH_SCALE
	player_icon.expand_mode = TextureRect.EXPAND_FIT_WIDTH
	player_icon.z_index = 1

	var other_icon = TextureRect.new()
	other_icon.texture = other_texture
	other_icon.stretch_mode = TextureRect.STRETCH_SCALE
	other_icon.expand_mode = TextureRect.EXPAND_FIT_WIDTH
	other_icon.z_index = 1


	if player.to_lower() == nameLabel1.text.to_lower():
		p1Color.add_child(player_icon)
		p2Color.add_child(other_icon)
		player1Color = player_color_string
		player2Color = other_color_string
	elif player.to_lower() == nameLabel2.text.to_lower():
		p2Color.add_child(player_icon)
		p1Color.add_child(other_icon)
		player2Color = player_color_string
		player1Color = other_color_string
	else:
		print("Player name not found:", player)

func _on_win(player :String):
	#gameend_popup.modal = true
	get_tree().paused = true
#	gameend_popup.pause_mode = 2
	#gameend_popup.mouse_filter = Control.MOUSE_FILTER_STOP
	$ModalBlocker.show()
	gameend_popup.show()
	message_label.text = "🎉 " + player + " won"
	if _last_final_score < 0:
		finalscore_label.text = "Final Score: " + str(_score_for_name(player))
	gameend_popup.popup_centered()


func _on_draw(score: int) -> void:
	get_tree().paused = true
	$ModalBlocker.show()
	gameend_popup.show()
	message_label.text = "🤝 Draw - both players reached %d points." % score
	finalscore_label.text = "Final Score: %d - %d" % [score, score]
	gameend_popup.popup_centered()


func _on_lost(player :String):
	var winner: String
	
	get_tree().paused = true
	#gameend_popup.process_mode = Node.PROCESS_MODE_ALWAYS
	#gameend_popup.pause_mode = 2
	#gameend_popup.modal = true
	$ModalBlocker.show()
#	gameend_popup.mouse_filter = Control.MOUSE_FILTER_STOP
	
	if player.to_lower() == nameLabel1.text.to_lower():
		winner = nameLabel2.text
	elif player.to_lower() == nameLabel2.text.to_lower():
		winner = nameLabel1.text
	else:
		winner = "Unknown 🤷"  
	
	message_label.text = "💀 " + player + " lost!\n🏆 " + winner + " won!"
	gameend_popup.show()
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
		print("Folder could not be opened")
		
func display_test_images():
	if ball_images.size() >= 6:
		for i in range(7):
			var texture_rect = TextureRect.new()
			texture_rect.texture = ball_images[i]
			texture_rect.stretch_mode = TextureRect.STRETCH_SCALE
			texture_rect.expand_mode = TextureRect.EXPAND_FIT_WIDTH
			texture_rect.z_index = 1
			p1Balls.add_child(texture_rect)

		for i in range(7, 15):
			var texture_rect = TextureRect.new()
			texture_rect.texture = ball_images[i]
			texture_rect.stretch_mode = TextureRect.STRETCH_SCALE
			texture_rect.expand_mode = TextureRect.EXPAND_FIT_WIDTH
			texture_rect.z_index = 1
			p2Balls.add_child(texture_rect)
	else:
		print("Not enough images loaded!")
		
func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	for child in subviewport.get_children():
		child.queue_free()
	var new_scene = load(scene_path).instantiate()
	subviewport.add_child(new_scene)

func _on_button_pressed() -> void:
	current_player = ""    
	turns_counter = 0
	player1Color = ""
	player2Color = ""
	#TODO Reset Actual Game Parameters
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
	var ball_map = {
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
	
	if ball_map.has(ball_color):
		var data = ball_map[ball_color]
		return str(data[0]) + "_" + data[1] +".png"
	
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


func _on_switch_turn_button_pressed() -> void:
	Gamemanager.switch_turn()
