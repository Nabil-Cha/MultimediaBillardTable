extends Label

# Live debug console, toggled with the pre-existing "debug_printer" input
# action (Ctrl+D, defined in project.godot but never wired to anything).
# Off by default: behaves exactly as before (a transient foul/win/loss
# flash that the next tracking frame hides). On: takes over the same label
# to show continuous Referee/Gamemanager state, and mirrors the toggle into
# GameLogger.DEBUG so its periodic console dump turns on with it.
var debug_mode := false

# How long a flashed message stays readable. Messages used to be hidden by
# the next balls_received frame from the AUTOLOAD DataReceiver - which fires
# 60x/s on the direct-UDP path (message flashes for one frame, unreadable)
# and NEVER on the MQTT path (frames arrive via the scene-node DataReceiver,
# so the message stuck forever). A plain timer behaves the same on both
# transports; each new message replaces the text and restarts the clock.
const MESSAGE_TIMEOUT_MS := 4000
var _message_until_ms := -1


func _ready() -> void:
	hide()
	SignalBus.rule_message.connect(_on_rule_message)
	SignalBus.player_lost.connect(_on_player_lost)
	SignalBus.player_won.connect(_on_player_won)
	SignalBus.player_draw.connect(_on_player_draw)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("debug_printer"):
		debug_mode = not debug_mode
		GameLogger.DEBUG = debug_mode
		print("[DEBUG] console ", "ON" if debug_mode else "OFF")
		if not debug_mode:
			hide()


func _process(_delta: float) -> void:
	if debug_mode:
		text = _build_debug_text()
		show()
	elif _message_until_ms >= 0 and Time.get_ticks_msec() >= _message_until_ms:
		_message_until_ms = -1
		hide()


func _flash(message: String) -> void:
	text = message
	_message_until_ms = Time.get_ticks_msec() + MESSAGE_TIMEOUT_MS
	show()


func _build_debug_text() -> String:
	var referee = get_tree().get_first_node_in_group("Referee")
	if referee == null or referee.ruleset_name == "":
		return "[DEBUG] No ruleset selected yet."

	var lines := []
	lines.append("[DEBUG] Mode: %s  |  Turn: %s" % [referee.ruleset_name, referee.turns_played_count])
	if Gamemanager.active_player != null:
		lines.append("On turn: %s  (color=%s, score=%s)" % [
			Gamemanager.active_player.name,
			Gamemanager.active_player.own_color,
			Gamemanager.active_player.score
		])
	lines.append("Remaining balls: %s" % str(referee.remaining_balls_numbers))
	if referee.ruleset_name == "Rotation" and referee.actual_rulset != null:
		# Rotation is played to a full clear (see RotationRuleHandler), so
		# winning_score() is no longer a hard end-of-game trigger - it's
		# the point past which a player can no longer be tied or passed,
		# kept here as reference, not as the actual win condition.
		lines.append("Ball count: %s  |  Max score: %s  |  Guaranteed win past: %s" % [
			referee.actual_rulset.ball_count,
			referee.actual_rulset.total_points(),
			referee.actual_rulset.winning_score()
		])
	if referee.actual_rulset != null and referee.ideal_ruleset != null:
		lines.append("Actual: %s" % str(referee.actual_rulset.ruleset))
		lines.append("Ideal:  %s" % str(referee.ideal_ruleset.ruleset))
	return "\n".join(PackedStringArray(lines))


func _on_rule_message(message: String) -> void:
	if not debug_mode:
		_flash(message)


func _on_player_lost(player: String) -> void:
	if not debug_mode:
		_flash("GAME OVER\n" + player + " lost\nBlack ball was pocketed too early")


func _on_player_won(player: String) -> void:
	if not debug_mode:
		_flash("GAME OVER\n" + player + " won")


func _on_player_draw(score: int) -> void:
	if not debug_mode:
		_flash("GAME OVER\nDraw - tied at " + str(score) + " points")
