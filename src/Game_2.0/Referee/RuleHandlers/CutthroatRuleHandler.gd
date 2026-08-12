class_name CutthroatRuleHandler
extends "res://Referee/RuleHandlers/BaseRuleHandler.gd"

# Cutthroat: three players, each owning a fixed group of five balls by
# selection order (player 0 -> 1-5, player 1 -> 6-10, player 2 -> 11-15).
# Pocketing any ball keeps the inning (including your own - legal self-harm);
# a player whose whole group is off the table is eliminated permanently
# (tracking cannot see re-spotted balls, so there is no spotting/revival);
# the last player with a ball of their own on the table wins immediately.
# BLACK is an ordinary ball here (#8, group 1) - no special loss rule.
const BALLS_PER_GROUP := 5
const GROUP_COUNT := 3

# Roster in join order (game_started fires before Gamemanager pops the first
# shooter, so this is all three players). Groups are fixed for the match.
var _players: Array = []
var _eliminated: Array = []

# Set once the win is resolved so a stray later pocket event can't declare a
# second winner (same guard RotationRuleHandler uses).
var _won := false


func on_game_started(players) -> void:
	_players = players.duplicate()
	_eliminated = []
	for player in _players:
		_eliminated.append(false)
		player.is_eliminated = false
	_won = false
	if _players.size() != GROUP_COUNT:
		push_warning("Cutthroat expects exactly %d players, got %d." % [GROUP_COUNT, _players.size()])
	SignalBus.cutthroat_balls_updated.emit(_remaining_snapshot())


func on_second_ball_moved(color: Variant) -> void:
	# Cutthroat has no first-contact restriction, so skip the base class'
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
		referee.update_flag("white_pocketed", true)
		SignalBus.rule_message.emit(referee.FOUL_CUE_BALL_POCKETED)

	# WHITE-safe (returns early for the cue ball); removes the ball from
	# referee.remaining_balls_numbers (idempotent on duplicate pocket events)
	# and sets the "pocketed" flag.
	_after_pocket(color)

	if color == "WHITE":
		return

	var ball_number = referee.colour_to_number(color)
	if ball_number == null:
		return
	_check_group_elimination(_owner_index(ball_number))


# Ball number -> owning group/player index: 1-5 -> 0, 6-10 -> 1, 11-15 -> 2.
func _owner_index(ball_number: int) -> int:
	return floori((ball_number - 1) / float(BALLS_PER_GROUP))


# Derived from remaining_balls_numbers (which only shrinks and is deduplicated
# in _remove_remaining_ball), so duplicate pocket events can't double-count.
func _remaining_in_group(group: int) -> int:
	var count := 0
	for ball_number in referee.remaining_balls_numbers:
		if _owner_index(ball_number) == group:
			count += 1
	return count


func _remaining_snapshot() -> Array:
	var snapshot: Array = []
	for group in range(GROUP_COUNT):
		snapshot.append(_remaining_in_group(group))
	return snapshot


func _check_group_elimination(group: int) -> void:
	SignalBus.cutthroat_balls_updated.emit(_remaining_snapshot())
	if group < 0 or group >= _players.size() or group >= _eliminated.size():
		return
	if _eliminated[group] or _remaining_in_group(group) > 0:
		return
	_eliminated[group] = true
	var group_owner: Player = _players[group]
	group_owner.is_eliminated = true
	print("[RULEDBG] Cutthroat: ", group_owner.name, " has no balls left - eliminated.")
	SignalBus.player_eliminated.emit(group_owner.name)
	SignalBus.rule_message.emit("Cutthroat: " + group_owner.name + " is eliminated.")
	if group_owner == Gamemanager.active_player:
		# Legal shot, but clearing your own group ends your inning - force the
		# turn switch through the flag mismatch in Referee.compare().
		referee.update_flag("self_eliminated", true)
	_check_win()


# Resolves the match once only one group still has balls on the table. Called
# after every elimination; the _won guard makes it idempotent.
func _check_win() -> void:
	if _won:
		return
	var alive: Array = []
	for group in range(mini(_players.size(), _eliminated.size())):
		if not _eliminated[group]:
			alive.append(group)
	if alive.size() != 1:
		return
	_won = true
	var winner: Player = _players[alive[0]]
	print(winner.player_name, " wins Cutthroat as the last player with balls on the table.")
	RankingManager.add_entry(referee.ruleset_name, winner.name, referee.calculate_score())
	SignalBus.player_won.emit(winner.name)


func describe_turn_result(flag: String, actual_value: Variant, ideal_value: Variant) -> String:
	if flag == "white_pocketed" and actual_value == true:
		return referee.FOUL_CUE_BALL_POCKETED
	if flag == "ball_off_table" and actual_value == true:
		return referee.FOUL_BALL_OFF_TABLE
	if flag == "self_eliminated" and actual_value == true:
		return "Cutthroat: " + Gamemanager.active_player.name + " pocketed their own last ball and is eliminated. Switching turn."
	if flag == "pocketed" and actual_value == false and ideal_value == true:
		return "Cutthroat turn ends: no ball was pocketed. Switching turn."
	return "Cutthroat rule mismatch: " + flag + "=" + str(actual_value) + " expected " + str(ideal_value) + ". Switching turn."
