class_name RotationRuleHandler
extends "res://Referee/RuleHandlers/BaseRuleHandler.gd"


var _won := false

# Score collected during current shot
var _pending_points := 0

# Was the first contact legal?
var _shot_was_legal := false

# Did player pocket something?
var _pocketed_this_shot := false

# Prevent duplicate tracking
var _pocketed_numbers: Array = []

var _last_scorer: Player = null

var _turn_resolution_pending := false
var _table_clear_pending := false



func on_game_started(_players) -> void:

	_won = false
	_pending_points = 0
	_shot_was_legal = false
	_pocketed_this_shot = false

	_pocketed_numbers.clear()

	_last_scorer = null

	_turn_resolution_pending = false
	_table_clear_pending = false





func on_first_ball_moved(color: Variant) -> void:

	_turn_resolution_pending = true

	super.on_first_ball_moved(color)





func on_second_ball_moved(color: Variant) -> void:

	_turn_resolution_pending = true

	referee.second_ball_touched = color


	var hit_ball = referee.colour_to_number(color)

	var lowest_ball = null

	if referee.remaining_balls_numbers.size() > 0:
		lowest_ball = referee.remaining_balls_numbers[0]


	_shot_was_legal = (
		hit_ball != null
		and hit_ball == lowest_ball
	)


	referee.update_flag(
		"lowest_first",
		_shot_was_legal
	)


	print(
		"[ROTATION] First hit:",
		hit_ball,
		" required:",
		lowest_ball,
		" legal:",
		_shot_was_legal
	)






func on_ball_pocketed(event: Variant) -> void:


	if referee.ideal_ruleset == null \
	or referee.actual_rulset == null:

		return


	var color = event["ballColor"]


	referee.remove_pocketed_ball.emit(color)


	_turn_resolution_pending = true



	if color == "WHITE":

		referee.update_flag(
			"white_pocketed",
			true
		)

		SignalBus.rule_message.emit(
			referee.FOUL_CUE_BALL_POCKETED
		)


		return




	var number = referee.colour_to_number(color)


	if number == null:
		return



	# Ignore duplicate tracking
	if _pocketed_numbers.has(number):

		print(
			"[ROTATION] Duplicate ignored:",
			number
		)

		return



	_pocketed_numbers.append(number)



	# IMPORTANT:
	# Do NOT check lowest_first here.
	# First contact decides legality.
	_pending_points += number

	_pocketed_this_shot = true



	print(
		"[ROTATION] Buffered ball ",
		number,
		" total=",
		_pending_points
	)



	_after_pocket(color)



	if referee.remaining_balls_numbers.is_empty():

		_table_clear_pending = true







func on_turn_end() -> bool:


	var legal_turn = _turn_matches_ideal_rules()



	if legal_turn \
	and _pending_points > 0 \
	and Gamemanager.active_player != null:


		Gamemanager.active_player.score += _pending_points


		_last_scorer = Gamemanager.active_player



		SignalBus.send_turn_score.emit(
			Gamemanager.active_player.score
		)



		print(
			"[ROTATION] Score:",
			Gamemanager.active_player.player_name,
			" +",
			_pending_points,
			" total:",
			Gamemanager.active_player.score
		)




	elif _pending_points > 0:


		print(
			"[ROTATION] Score discarded because foul"
		)





	# Winner

	if not _won \
	and Gamemanager.active_player != null \
	and referee.actual_rulset != null \
	and Gamemanager.active_player.score >= referee.actual_rulset.winning_score():


		_register_win(
			Gamemanager.active_player
		)


		return true






	if _table_clear_pending \
	or referee.remaining_balls_numbers.is_empty():

		_table_clear_pending = false

		_resolve_table_cleared()

		return true





	_reset_shot()


	# VERY IMPORTANT:
	# false allows Referee.compare()
	# to execute and update Helper Window
	return false







func _turn_matches_ideal_rules() -> bool:


	if referee.actual_rulset == null \
	or referee.ideal_ruleset == null:

		return false



	for key in referee.ideal_ruleset.ruleset.keys():

		if referee.actual_rulset.ruleset[key] \
		!= referee.ideal_ruleset.ruleset[key]:

			return false



	return true







func on_table_cleared() -> void:


	_table_clear_pending = true


	if _turn_resolution_pending:

		return



	_resolve_table_cleared()







func _resolve_table_cleared() -> void:


	if _won:
		return


	var winner = null


	for player in Gamemanager.players:

		if winner == null or player.score > winner.score:

			winner = player



	if winner != null:

		_register_win(winner)







func _register_win(player: Player) -> void:


	if _won:
		return



	_won = true



	print(
		"[ROTATION] WINNER:",
		player.player_name
	)



	RankingManager.add_entry(
		referee.ruleset_name,
		player.name,
		referee.calculate_score()
	)



	SignalBus.player_won.emit(
		player.name
	)







func _reset_shot() -> void:


	_pending_points = 0

	_shot_was_legal = false

	_pocketed_this_shot = false

	_pocketed_numbers.clear()

	_turn_resolution_pending = false