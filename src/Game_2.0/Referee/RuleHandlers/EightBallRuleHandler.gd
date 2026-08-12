class_name EightBallRuleHandler
extends "res://Referee/RuleHandlers/BaseRuleHandler.gd"


func describe_turn_result(flag: String, actual_value: Variant, ideal_value: Variant) -> String:
	if flag == "white_first" and actual_value == false and ideal_value == true:
		return referee.FOUL_NO_OBJECT_BALL_CONTACT
	if flag == "own_first" and actual_value == false:
		return referee.FOUL_WRONG_BALL_FIRST
	if flag == "black_pocketed" and actual_value == true:
		return referee.FOUL_BLACK_TOO_EARLY
	if flag == "own_pocketed" and actual_value == false and ideal_value == true:
		return "Eight Ball turn ends: no own ball was pocketed. Switching turn."
	if flag == "white_pocketed" and actual_value == true:
		return referee.FOUL_CUE_BALL_POCKETED
	if flag == "ball_off_table" and actual_value == true:
		return referee.FOUL_BALL_OFF_TABLE
	return "Eight Ball rule mismatch: " + flag + "=" + str(actual_value) + " expected " + str(ideal_value) + ". Switching turn."


func on_second_ball_moved(color: Variant) -> void:
	referee.second_ball_touched = color

	if Gamemanager.active_player == null:
		print("EightBallRuleHandler: on_second_ball_moved fired but Gamemanager.active_player is null, skipping own_first logic.")
		_update_lowest_first(color)
		return

	if color == "WHITE":
		referee.update_flag("white_first", false)
		referee.update_flag("own_first", false)
	elif color == "BLACK":
		referee.update_flag("own_first", false)
	elif color.contains("_"):
		if Gamemanager.active_player.own_color == "STRIPED":
			referee.update_flag("own_first", true)
		elif Gamemanager.active_player.own_color == "NONE":
			# Open table (WPA 3.4): any object ball except the eight may be
			# struck first, so this contact is legal - no wrong-ball-first foul.
			referee.update_flag("own_first", true)
		else:
			referee.update_flag("own_first", false)
	else:
		if Gamemanager.active_player.own_color == "FULL":
			referee.update_flag("own_first", true)
		elif Gamemanager.active_player.own_color == "NONE":
			# Open table (WPA 3.4): any object ball except the eight may be
			# struck first, so this contact is legal - no wrong-ball-first foul.
			referee.update_flag("own_first", true)
		else:
			referee.update_flag("own_first", false)

	_update_lowest_first(color)


func on_ball_pocketed(event: Variant) -> void:
	if referee.ideal_ruleset == null or referee.actual_rulset == null:
		print("Ignoring pocket event because no ruleset is selected yet.")
		return

	if Gamemanager.active_player == null:
		print("EightBallRuleHandler: on_ball_pocketed fired but Gamemanager.active_player is null, skipping.")
		return

	var color = event["ballColor"]
	print(color)
	referee.remove_pocketed_ball.emit(color)

	if color == "WHITE":
		referee.update_flag("white_pocketed", true)
		SignalBus.rule_message.emit(referee.FOUL_CUE_BALL_POCKETED)
	elif color == "BLACK":
		var scratched: bool = referee.actual_rulset.ruleset.get("white_pocketed", false)
		if scratched:
			referee.update_flag("black_pocketed", true)
			print("Eight Ball loss: black ball pocketed on a scratch.")
			SignalBus.rule_message.emit(referee.FOUL_CUE_BALL_POCKETED)
			print("Player lost: ", Gamemanager.active_player.name)
			SignalBus.player_lost.emit(Gamemanager.active_player.name)
		elif _own_group_cleared() and referee.ideal_ruleset.ruleset.has("black_pocketed"):
			_register_win()
		else:
			referee.update_flag("black_pocketed", true)
			print("Eight Ball loss: black ball was pocketed before the active player cleared their group.")
			SignalBus.rule_message.emit(referee.FOUL_BLACK_TOO_EARLY)
			print("Player lost: ", Gamemanager.active_player.name)
			SignalBus.player_lost.emit(Gamemanager.active_player.name)
	elif color.contains("_"):
		if Gamemanager.active_player.own_color == "STRIPED":
			_register_confirmed_own_pot(color)
		elif Gamemanager.active_player.own_color == "NONE":
			referee.update_flag("own_pocketed", true)
			referee.update_flag("own_first", true)
			Gamemanager.set_color("STRIPED")
			referee.award_eight_ball_pot_point()
	else:
		if Gamemanager.active_player.own_color == "FULL":
			_register_confirmed_own_pot(color)
		elif Gamemanager.active_player.own_color == "NONE":
			referee.update_flag("own_pocketed", true)
			referee.update_flag("own_first", true)
			Gamemanager.set_color("FULL")
			referee.award_eight_ball_pot_point()

	_after_pocket(color)


# The current tracking contract has positions but no collision-order field.
# Observer's "second ball" is therefore the first object whose displacement is
# confirmed, which can be a later carom ball rather than the ball the cue hit
# first. When the camera also confirms that the shooter pocketed their own
# group, prefer that hard pocket fact over a contradictory movement-order
# heuristic. This avoids false WRONG_BALL_FIRST fouls on valid physical-table
# pots. A dry shot still uses the movement candidate and can foul normally.
# Trade-off: a real wrong-first combo that later pockets an own ball cannot be
# distinguished until tracking supplies an explicit first-contact event.
func _register_confirmed_own_pot(color: String) -> void:
	if not referee.actual_rulset.ruleset.get("own_first", false):
		print("[RULEDBG] Own pot ", color,
			" overrides uncertain first-contact candidate ", referee.second_ball_touched)
	referee.update_flag("own_first", true)
	referee.update_flag("own_pocketed", true)
	referee.award_eight_ball_pot_point()


# Win-gate source for "did the shooter clear their group before the 8":
# reads the rack model (referee.remaining_balls_numbers) instead of the
# Observer's all_full/striped_pocketed flags. The Observer increments its
# group counters only AFTER re-emitting each pocket event (observer.gd), so
# when the last group ball and the 8 drop on the SAME stroke the flag can
# still be false while the 8 is being handled -> false loss on a legal win
# (WPA 3.8). remaining_balls_numbers is updated synchronously per pocket
# event by _after_pocket on this same referee instance (the scene Referee,
# fed by the live pocket pipeline in Main.tscn), and unlike the event
# counters it cannot be inflated towards a false win by duplicate pocket
# events. Do NOT switch this back to the all_*_pocketed flags.
func _own_group_cleared() -> bool:
	var group_numbers: Array
	match Gamemanager.active_player.own_color:
		"FULL":
			group_numbers = range(1, 8)    # solids 1-7
		"STRIPED":
			group_numbers = range(9, 16)   # stripes 9-15
		_:
			# Open table (NONE): the shooter has no group yet, so the 8 can
			# never be their legal game ball - same outcome as the old flags.
			return false
	for number in group_numbers:
		if referee.remaining_balls_numbers.has(number):
			return false
	return true


func _register_win() -> void:
	print("Player won")
	RankingManager.add_entry(referee.ruleset_name, Gamemanager.active_player.name, referee.calculate_score())
	SignalBus.player_won.emit(Gamemanager.active_player.name)
