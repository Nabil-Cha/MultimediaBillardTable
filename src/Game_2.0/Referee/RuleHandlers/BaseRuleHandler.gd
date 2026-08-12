class_name BaseRuleHandler
extends RefCounted

var referee


func _init(referee_node):
	referee = referee_node


func describe_turn_result(flag: String, actual_value: Variant, ideal_value: Variant) -> String:
	if flag == "white_first" and actual_value == false and ideal_value == true:
		return referee.FOUL_NO_OBJECT_BALL_CONTACT
	if flag == "lowest_first" and actual_value == false and ideal_value == true:
		return referee.FOUL_WRONG_BALL_FIRST
	if flag == "white_pocketed" and actual_value == true:
		return referee.FOUL_CUE_BALL_POCKETED
	if flag == "ball_off_table" and actual_value == true:
		return referee.FOUL_BALL_OFF_TABLE
	return referee.ruleset_name + " rule mismatch: " + flag + "=" + str(actual_value) + " expected " + str(ideal_value) + ". Switching turn."


func on_first_ball_moved(color: Variant) -> void:
	referee.update_flag("white_first", color == "WHITE")


func on_second_ball_moved(color: Variant) -> void:
	referee.second_ball_touched = color
	_update_lowest_first(color)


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

	_after_pocket(color)


func _after_pocket(color: String) -> void:
	# A cue-ball scratch is not "a ball pocketed" - it must not satisfy the
	# ideal_ruleset's pocketed==true expectation. Currently masked because
	# white_pocketed is checked first in compare(), but correct regardless
	# of dictionary key order.
	if color == "WHITE":
		return
	# An unidentifiable ball must not count as "shooter pocketed a ball"
	# either: colour_to_number() has no case for it, so the rack model and
	# score would not change - only the flag would lie. The Observer already
	# quarantines UNKNOWN pocket events before they reach any handler; this
	# guards every other unmapped label that might slip through.
	if referee.colour_to_number(color) == null:
		print("[RULEDBG] Pocket event for unmapped color '", color, "' - not counted as a pocketed ball.")
		return
	_remove_remaining_ball(color)
	referee.update_flag("pocketed", true)


func _remove_remaining_ball(color: String) -> void:
	var ball_number = referee.colour_to_number(color)
	if ball_number == null:
		return

	var index = referee.remaining_balls_numbers.find(ball_number)
	if index >= 0:
		referee.remaining_balls_numbers.remove_at(index)


func _update_lowest_first(color: String) -> void:
	var ball_number = referee.colour_to_number(color)
	var lowest = referee.remaining_balls_numbers[0] if referee.remaining_balls_numbers.size() > 0 else null
	var is_lowest: bool = ball_number != null and lowest != null and lowest == ball_number
	# DEBUG(rules): trace lowest-ball-first detection. Remove once turn/foul logic is verified.
	print("[RULEDBG] first object ball hit=", color, " (#", ball_number, "), lowest on table=#", lowest, " -> lowest_first=", is_lowest)
	referee.update_flag("lowest_first", is_lowest)
