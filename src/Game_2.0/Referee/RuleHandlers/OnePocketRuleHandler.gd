class_name OnePocketRuleHandler
extends "res://Referee/RuleHandlers/BaseRuleHandler.gd"

# One Pocket: two players, each owning one corner pocket on the foot rail
# (the rack end). Only balls in a player's own pocket score for that player
# (one point per ball, the 8-ball is an ordinary ball); a ball into the
# opponent's pocket scores for the opponent; a ball into any of the four
# neutral pockets is dead - it stays down and scores for nobody (tracking
# cannot see re-spotted balls, so there is no spotting; same deliberate
# limitation as Cutthroat). A shot only keeps the inning when it scored into
# the shooter's own pocket.

const WINNING_SCORE := 8

# Default target pockets by join order, in the canonical pocket numbering
# shared by the camera and the simulation physics (0=top-right, 1=top-middle,
# 2=top-left, 3=bottom-right, 4=bottom-middle, 5=bottom-left; see
# docs/Tracking-to-Game-Data-Contract.md). Both targets sit on the right
# short rail - the rack end in the simulation. Flip to [2, 5] if the
# real-table check shows the rack end is the camera's left.
const TARGET_POCKETS := [0, 3]

const POCKET_NAMES := {
	0: "top-right",
	1: "top-middle",
	2: "top-left",
	3: "bottom-right",
	4: "bottom-middle",
	5: "bottom-left",
}

# Loss of rack after this many consecutive fouls 
const MAX_CONSECUTIVE_FOULS := 3

# Roster in join order (game_started fires before Gamemanager pops the first
# shooter, so this is both players). Scores are kept here and NOT on
# Player.score: game_start resets Player.score only after popping the first
# shooter (pre-existing bug, see docs/GameMode/cutthroat.md), so a stale
# value could leak in - handler-local state resets reliably, like
# Cutthroat's _eliminated array.
var _players: Array = []
var _scores: Array = []
var _consecutive_fouls: Array = []

# Live pocket assignment (player join order -> pocket id). Defaults to
# TARGET_POCKETS; the One Pocket setup screen overwrites it with the
# breaker's choice BEFORE game_start, so on_game_started must not reset it.
var target_pockets: Array = TARGET_POCKETS.duplicate()

# Set once the win/draw is resolved so a stray later pocket event can't
# declare a second winner (same guard Rotation and Cutthroat use).
var _won := false


func on_game_started(players) -> void:
	_players = players.duplicate()
	_scores = []
	_consecutive_fouls = []
	for player in _players:
		_scores.append(0)
		_consecutive_fouls.append(0)
	_won = false
	if _players.size() != target_pockets.size():
		push_warning("One Pocket expects exactly %d players, got %d." % [target_pockets.size(), _players.size()])
	_emit_state()


func set_breaker_pocket(pocket_id: int) -> void:
	if not TARGET_POCKETS.has(pocket_id):
		push_warning("One Pocket: %d is not a foot pocket (expected one of %s)." % [pocket_id, str(TARGET_POCKETS)])
		return
	var other: int = TARGET_POCKETS[1] if pocket_id == TARGET_POCKETS[0] else TARGET_POCKETS[0]
	target_pockets = [pocket_id, other]
	print("[RULEDBG] One Pocket: breaker pocket set to ", POCKET_NAMES.get(pocket_id, str(pocket_id)))
	_emit_state()


func on_second_ball_moved(color: Variant) -> void:
	# One Pocket has no first-contact restriction, so skip the base class'
	# lowest_first bookkeeping (the flag isn't in our dict anyway).
	referee.second_ball_touched = color


func on_ball_pocketed(event: Variant) -> void:
	if referee.ideal_ruleset == null or referee.actual_rulset == null:
		print("Ignoring pocket event because no ruleset is selected yet.")
		return

	var color = event["ballColor"]
	print(color)
	referee.remove_pocketed_ball.emit(color)

	if color == "WHITE":
		# A scratch never scores, whichever pocket it fell into. The -1
		# penalty is applied once per stroke in on_turn_end.
		referee.update_flag("white_pocketed", true)
		SignalBus.rule_message.emit(referee.FOUL_CUE_BALL_POCKETED)
		return

	# Duplicate pocket events (camera re-detections) must not double-score:
	# only a ball that is still in the rack model counts, and _after_pocket
	# below removes it, making this check idempotent (Cutthroat's trick).
	var ball_number = referee.colour_to_number(color)
	var is_first_report: bool = ball_number != null and referee.remaining_balls_numbers.has(ball_number)

	_after_pocket(color)

	# JSON numbers arrive as floats; a missing pocket field degrades to a
	# neutral (dead) ball rather than guessing an owner.
	var pocket := int(event.get("pocket", -1))

	if is_first_report:
		var pocket_owner := _pocket_owner(pocket)
		# The upper bound guards a pocket event arriving before on_game_started
		# populated the roster (same defensive style as Cutthroat's group check).
		if pocket_owner >= 0 and pocket_owner < _scores.size():
			_scores[pocket_owner] += 1
			var owner_player: Player = _players[pocket_owner]
			# player_name, not name: the node name gets auto-renamed to
			# "@Node@..." when a player node collides, while player_name keeps
			# the real name (set before add_child).
			print("[RULEDBG] One Pocket: ", color, " into ", POCKET_NAMES.get(pocket, str(pocket)),
				" -> point for ", owner_player.player_name, " (", _scores[pocket_owner], "/", WINNING_SCORE, ")")
			if pocket_owner == _active_player_index():
				referee.update_flag("own_pocket_scored", true)
				# Own-pocket scores used to be silent (only scoreboard/tray moved)
				# and testers read that as "pocketing not detected" - announce it.
				SignalBus.rule_message.emit("One Pocket: " + owner_player.player_name + " scored (" + str(_scores[pocket_owner]) + "/" + str(WINNING_SCORE) + ") - inning continues.")
			else:
				SignalBus.rule_message.emit("One Pocket: " + color + " fell into " + owner_player.player_name + "'s pocket - their point.")
			_emit_state()
			if _scores[pocket_owner] >= WINNING_SCORE:
				_register_win(pocket_owner)
		else:
			print("[RULEDBG] One Pocket: ", color, " died in neutral pocket ", POCKET_NAMES.get(pocket, str(pocket)), ".")
	else:
		# Camera re-detections or a scenario fired mid-match: the ball already
		# left the rack model, so it must not score twice. Print it so a
		# swallowed event is visible instead of mysterious (2026-07-02 log audit).
		print("[RULEDBG] One Pocket: duplicate/unknown pocket event ignored (", color, " into ", POCKET_NAMES.get(pocket, str(pocket)), ").")

	# The rules model says the rack is empty. (The Observer also signals a
	# physically-cleared table independently - see on_table_cleared - which is
	# the robust path when tracking and the model disagree.)
	if referee.remaining_balls_numbers.is_empty():
		on_table_cleared()


# Called by Referee before its shared compare()/turn-switch path, i.e. exactly
# once per stroke, while Gamemanager.active_player is still the shooter.
# Applies the foul penalty and the three-consecutive-fouls rule; scoring
# itself happens at pocket-event time
# Returns true when the match ended here, so Referee skips the redundant
# compare/turn-switch sequence.
func on_turn_end() -> bool:
	if referee.actual_rulset == null or referee.ideal_ruleset == null:
		return false

	var fouled: bool = referee.actual_rulset.ruleset.get("white_pocketed", false) \
		or referee.actual_rulset.ruleset.get("ball_off_table", false)
	var shooter := _active_player_index()
	if shooter < 0 or shooter >= _scores.size():
		return false

	# Foul penalty: one point, and the score may go negative
	if fouled and not _won:
		_scores[shooter] -= 1
		print("[RULEDBG] One Pocket: foul, ", _players[shooter].player_name, " loses a point (", _scores[shooter], "/", WINNING_SCORE, ")")
		_consecutive_fouls[shooter] += 1
		_emit_state()
		if _consecutive_fouls[shooter] == MAX_CONSECUTIVE_FOULS - 1:
			SignalBus.rule_message.emit("One Pocket: " + _players[shooter].player_name + " is on two fouls - a third consecutive foul loses the rack!")
		elif _consecutive_fouls[shooter] >= MAX_CONSECUTIVE_FOULS:
			_register_three_foul_loss(shooter)
			return true
	elif not fouled:
		_consecutive_fouls[shooter] = 0

	return false


# Pocket index -> owning player index in join order, or -1 for the four
# neutral pockets (and for unknown/missing pocket ids).
func _pocket_owner(pocket: int) -> int:
	return target_pockets.find(pocket)


func _active_player_index() -> int:
	return _players.find(Gamemanager.active_player)


func _emit_state() -> void:
	SignalBus.one_pocket_state_updated.emit(_scores.duplicate(), target_pockets.duplicate())


# Resolves the match when the table is empty before anyone reached
# WINNING_SCORE (balls dying in neutral pockets can make it unreachable):
# best score wins, an exact tie is a draw. Called from two independent
# triggers - the rules model emptying, and the Observer reporting a
# physically cleared table - so the _won guard makes it idempotent.
func on_table_cleared() -> void:
	if _won:
		return
	_won = true

	var best_score := -1000
	for score in _scores:
		if score > best_score:
			best_score = score
	var leaders: Array = []
	for i in range(_players.size()):
		if _scores[i] == best_score:
			leaders.append(i)

	if leaders.size() != 1:
		print("[RULEDBG] One Pocket: table cleared, tied at ", best_score, " - draw.")
		SignalBus.player_draw.emit(best_score)
		return

	var winner: Player = _players[leaders[0]]
	print(winner.player_name, " wins One Pocket on points after the table cleared: ", best_score)
	# player_name, not name: survives the "@Node@..." auto-rename when the
	# roster-accumulation bug duplicates players, and matches the HUD labels.
	RankingManager.add_entry(referee.ruleset_name, winner.player_name, referee.calculate_score())
	SignalBus.player_won.emit(winner.player_name)


func _register_win(player_index: int) -> void:
	if _won:
		return
	_won = true
	var winner: Player = _players[player_index]
	print(winner.player_name, " wins One Pocket with ", _scores[player_index], " balls in their pocket.")
	RankingManager.add_entry(referee.ruleset_name, winner.player_name, referee.calculate_score())
	SignalBus.player_won.emit(winner.player_name)


func _register_three_foul_loss(loser_index: int) -> void:
	if _won:
		return
	_won = true
	var loser: Player = _players[loser_index]
	var winner: Player = _players[(loser_index + 1) % _players.size()]
	SignalBus.rule_message.emit("One Pocket: " + loser.player_name + " committed three consecutive fouls - loss of rack.")
	print(loser.player_name, " loses One Pocket on three consecutive fouls; ", winner.player_name, " wins.")
	SignalBus.player_lost.emit(loser.player_name)
	RankingManager.add_entry(referee.ruleset_name, winner.player_name, referee.calculate_score())
	SignalBus.player_won.emit(winner.player_name)


# Turn-result messages only - the foul penalty itself is applied in
# on_turn_end (which Referee calls exactly once per stroke), not here.
func describe_turn_result(flag: String, actual_value: Variant, ideal_value: Variant) -> String:
	if flag == "white_pocketed" and actual_value == true:
		return referee.FOUL_CUE_BALL_POCKETED
	if flag == "ball_off_table" and actual_value == true:
		return referee.FOUL_BALL_OFF_TABLE
	if flag == "own_pocket_scored" and actual_value == false and ideal_value == true:
		return "One Pocket turn ends: no ball in own pocket. Switching turn."
	return "One Pocket rule mismatch: " + flag + "=" + str(actual_value) + " expected " + str(ideal_value) + ". Switching turn."
