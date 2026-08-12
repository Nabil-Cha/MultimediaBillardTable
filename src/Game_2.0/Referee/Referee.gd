extends Node
#class_name Referee

const BaseRuleHandlerScript = preload("res://Referee/RuleHandlers/BaseRuleHandler.gd")
const EightBallRuleHandlerScript = preload("res://Referee/RuleHandlers/EightBallRuleHandler.gd")
const NineBallRuleHandlerScript = preload("res://Referee/RuleHandlers/NineBallRuleHandler.gd")
const RotationRuleHandlerScript = preload("res://Referee/RuleHandlers/RotationRuleHandler.gd")
const CutthroatRuleHandlerScript = preload("res://Referee/RuleHandlers/CutthroatRuleHandler.gd")
const OnePocketRuleHandlerScript = preload("res://Referee/RuleHandlers/OnePocketRuleHandler.gd")

var ideal_ruleset : BaseRuleset
var actual_rulset : BaseRuleset
var rule_handler

var ruleset_name : String

var all_striped_pocketed : bool = false
var all_full_pocketed : bool = false

var second_ball_touched
var remaining_balls_numbers : Array

# Rack auto-sizing (Rotation): the set of object-ball numbers seen on the
# table is captured from tracking between game start and the first pocket,
# then locked. Lets a 3..15 ball game size itself to whatever is racked
# instead of assuming a full 15-ball rack.
var _rack_capturing : bool = false
var _rack_set : Dictionary = {}

var turns_played_count : int = 0
var player_bonus_list : Dictionary = {}
var multiple_pocketed : float = 0.0 #resets at the end of every turn

# Balls potted THIS turn, held back from the HUD until compare() resolves
# whether the turn was legal or a foul - credit goes to the shooter on a
# legal shot, or the opponent on a foul (switch_turn() has already made
# them Gamemanager.active_player by the time we attribute these).
var _pending_potted_this_turn: Array = []

const FOUL_BALL_OFF_TABLE := "FOUL:BALL_OFF_TABLE"
const FOUL_BLACK_TOO_EARLY := "FOUL:BLACK_TOO_EARLY"
const FOUL_CUE_BALL_POCKETED := "FOUL:CUE_BALL_POCKETED"
const FOUL_WRONG_BALL_FIRST := "FOUL:WRONG_BALL_FIRST"
const FOUL_WRONG_BALL_TOUCHED := "FOUL:WRONG_BALL_TOUCHED"
const FOUL_NO_OBJECT_BALL_CONTACT := "FOUL:NO_OBJECT_BALL_CONTACT"

# Only these mismatches are fouls. Inning requirements such as "pocketed" or
# "own_pocketed" ending false are ordinary dry/missed turns and must never
# enter the foul branch merely because both outcomes switch the active player.
const FOUL_FLAGS := {
	"white_first": true,
	"own_first": true,
	"lowest_first": true,
	"white_pocketed": true,
	"black_pocketed": true,
	"ball_off_table": true,
}

# Most recently adjudicated foul. Empty until the first foul of a match. This
# mirrors SignalBus.foul_committed for state-based consumers that attach late.
var last_foul: Dictionary = {}
# True after a non-terminal foul until the incoming player confirms that the
# physical cue ball has been placed. While this is true Referee deliberately
# does not emit start_new_turn, so Observer keeps treating table movement as
# setup instead of mistaking cue-ball placement for a shot.
var awaiting_ball_in_hand: bool = false

signal start_new_turn()
signal remove_pocketed_ball(color : String)


func _ready() -> void:
	rule_handler = BaseRuleHandlerScript.new(self)

	SignalBus.init_player.connect(_on_referee_init_player)
	SignalBus.game_started.connect(_on_game_started)
	SignalBus.rack_observed.connect(_on_rack_observed)
	SignalBus.table_cleared.connect(_on_table_cleared)
	SignalBus.ball_in_hand_confirmed.connect(_on_ball_in_hand_confirmed)

	_reset_match_state()


func _on_referee_init_player(name):
	player_bonus_list[name] = 1


func _reset_remaining_balls() -> void:
	# No ruleset is selected yet at startup (before select_ruleset() runs) -
	# fall back to a full 15-ball rack so remaining_balls_numbers is never
	# empty. Once a mode is picked, actual_rulset.ball_count drives this, so
	# a mode using fewer balls (e.g. Nine-Ball, or a reduced-rack variant)
	# never has to touch this function.
	if actual_rulset != null:
		remaining_balls_numbers = actual_rulset.get_ball_numbers()
	else:
		remaining_balls_numbers = range(1, 16)


func _on_game_started(_players) -> void:
	# A new match must start from a clean slate, otherwise the lowest-ball
	# tracker and pocket flags carry over and corrupt foul/win detection.
	_reset_match_state()
	# Hand the roster to rule handlers that need it (Cutthroat maps players to
	# fixed ball groups by join order). Guarded like _on_table_cleared: only
	# handlers that define the hook are called, so other modes are unaffected.
	if rule_handler != null and rule_handler.has_method("on_game_started"):
		rule_handler.on_game_started(_players)
	print("[RULEDBG] New game: referee reset. remaining=", remaining_balls_numbers)


# Sizes the Rotation rack to the balls actually on the table. Other modes keep
# their fixed rack so this cannot regress their logic. Unions the balls seen
# across frames (handles balls appearing over several frames) until the first
# pocket locks it via on_ball_pocketed.
func _on_rack_observed(colors: Array) -> void:
	if ruleset_name != "Rotation" or not _rack_capturing:
		return
	var changed := false
	for color in colors:
		var number = colour_to_number(color)
		if number != null and not _rack_set.has(number):
			_rack_set[number] = true
			changed = true
	if not changed:
		return
	var numbers: Array = _rack_set.keys()
	numbers.sort()
	# Ignore implausibly small partial frames; a real Rotation rack is >= 3.
	if numbers.size() < BaseRuleset.MIN_BALL_COUNT:
		return
	remaining_balls_numbers = numbers.duplicate()
	if actual_rulset != null:
		actual_rulset.ball_count = numbers.size()
	if ideal_ruleset != null:
		ideal_ruleset.ball_count = numbers.size()
	print("[RULEDBG] Rotation rack sized from table: ", numbers)


func reset():
	if ideal_ruleset != null:
		ideal_ruleset.queue_free()
		ideal_ruleset = null
	if actual_rulset != null:
		actual_rulset.queue_free()
		actual_rulset = null

	_reset_match_state()


func _reset_match_state() -> void:
	all_full_pocketed = false
	all_striped_pocketed = false
	second_ball_touched = null
	turns_played_count = 0
	multiple_pocketed = 0.0
	_pending_potted_this_turn.clear()
	last_foul.clear()
	awaiting_ball_in_hand = false

	# Ball-count aware: Rotation may rack fewer than 15 (falls back to a full
	# rack until a ruleset is selected). Replaces the old hardcoded 1..15 loop.
	_reset_remaining_balls()

	# Arm rack auto-sizing from tracking (Rotation only); locked on first pocket.
	_rack_capturing = true
	_rack_set = {}

	for player_name in player_bonus_list.keys():
		player_bonus_list[player_name] = 1


func on_turn_end():
	#print("Referee noticed turn end!")

	turns_played_count += 1
	_award_nine_ball_pot_score()

	if rule_handler != null and rule_handler.has_method("on_turn_end") and rule_handler.on_turn_end():
		return

	compare()


# Nine Ball uses a simple running score of one point per confirmed object ball.
# Award it before the handler's rack-decision hook because pocketing the 9 can
# end the rack without entering compare(). The pending list excludes WHITE and
# UNKNOWN, and Observer removes duplicate object-ball events.
func _award_nine_ball_pot_score() -> void:
	if ruleset_name != "NineBall" or Gamemanager.active_player == null:
		return
	var shooter_name: String = Gamemanager.active_player.name
	var confirmed_pots := 0
	for entry in _pending_potted_this_turn:
		if entry["shooter"] == shooter_name:
			confirmed_pots += 1
	if confirmed_pots == 0:
		return
	Gamemanager.active_player.score += confirmed_pots
	print("[RULEDBG] Nine Ball: ", shooter_name, " scored ", confirmed_pots,
		" confirmed ball(s), total=", Gamemanager.active_player.score)
	SignalBus.send_turn_score.emit(Gamemanager.active_player.score)


func compare():
	#print(actual_rulset.ruleset)
	#print(ideal_ruleset.ruleset)

	if actual_rulset != null and ideal_ruleset != null:
		print("[RULEDBG] turn-end compare actual=", actual_rulset.ruleset, " ideal=", ideal_ruleset.ruleset)
		var fouled := false
		# Finalize Eight-Ball's separate combo value before any outcome can
		# switch the active player. The in-game score itself is a simple running
		# count and is awarded when each own-group pocket is confirmed.
		_finalize_eight_ball_combo()

		# Scan every mismatch. A real foul must win over a benign inning-ending
		# mismatch regardless of dictionary insertion order. Physical outcomes are
		# considered first. For contact flags, an observed object candidate makes
		# wrong-first more informative; without one, white_first correctly reports
		# NO_OBJECT_BALL_CONTACT instead of inventing a wrong-ball contact.
		var comparison_order: Array = []
		for priority_key in ["white_pocketed", "ball_off_table", "black_pocketed"]:
			if ideal_ruleset.ruleset.has(priority_key):
				comparison_order.append(priority_key)
		var contact_order: Array = ["own_first", "lowest_first", "white_first"] \
				if second_ball_touched != null else ["white_first", "own_first", "lowest_first"]
		for contact_key in contact_order:
			if ideal_ruleset.ruleset.has(contact_key) and not comparison_order.has(contact_key):
				comparison_order.append(contact_key)
		for ruleset_key in ideal_ruleset.ruleset.keys():
			if not comparison_order.has(ruleset_key):
				comparison_order.append(ruleset_key)

		var first_mismatch_message := ""
		var selected_foul_flag := ""
		var selected_foul_message := ""
		for key in comparison_order:
			if ideal_ruleset.ruleset[key] != actual_rulset.ruleset[key]:
				var turn_result_message = _describe_turn_result(key, actual_rulset.ruleset[key], ideal_ruleset.ruleset[key])
				print("[RULEDBG] -> mismatch on flag '", key, "': ", turn_result_message)
				if first_mismatch_message.is_empty():
					first_mismatch_message = turn_result_message
				# own_first/lowest_first describe WHICH object was contacted. Their
				# default false value must not become WRONG_BALL_FIRST when no object
				# contact was observed at all; that is a distinct no-contact foul.
				if second_ball_touched == null and key in ["own_first", "lowest_first"]:
					continue
				if selected_foul_flag.is_empty() \
						and _is_foul_mismatch(key, actual_rulset.ruleset[key], ideal_ruleset.ruleset[key]):
					selected_foul_flag = key
					selected_foul_message = turn_result_message

		# white_first records that the cue ball started the stroke; it can be true
		# even when the cue ball never reaches an object. Derive the actual
		# no-contact foul from the absence of a confirmed first object candidate.
		var requires_object_contact: bool = ideal_ruleset.ruleset.has("own_first") \
				or ideal_ruleset.ruleset.has("lowest_first")
		if selected_foul_flag.is_empty() and requires_object_contact \
				and second_ball_touched == null:
			selected_foul_flag = "white_first"
			selected_foul_message = FOUL_NO_OBJECT_BALL_CONTACT

		if not selected_foul_flag.is_empty():
			fouled = true
			print(selected_foul_message)
			SignalBus.rule_message.emit(selected_foul_message)
			_commit_foul(selected_foul_flag, selected_foul_message)
		elif not first_mismatch_message.is_empty():
			# Ordinary end of inning (for example, no legal pot). This remains a
			# deliberately separate transition from the foul path above.
			print(first_mismatch_message)
			SignalBus.rule_message.emit(first_mismatch_message)
			Gamemanager.switch_turn()

		# Attribute this turn's potted balls now that we know the outcome.
		# Legal shot: credit stays with whoever actually potted it. Foul:
		# credit moves to the opponent - switch_turn() above already made
		# them the active player, so Gamemanager.active_player IS the
		# opponent at this point.
		var credited_player = Gamemanager.active_player.name if (fouled and Gamemanager.active_player != null) else ""
		for entry in _pending_potted_this_turn:
			var potted_ball = entry["event"].duplicate()
			potted_ball["creditPlayer"] = credited_player if fouled else entry["shooter"]
			SignalBus.display_pottedball.emit(potted_ball)
		_pending_potted_this_turn.clear()

		# Clear the shot result before either waiting for physical cue-ball
		# placement or starting the next ordinary turn.
		actual_rulset.clear()
		if awaiting_ball_in_hand:
			print("[RULEDBG] Ball in hand: waiting for ",
				last_foul.get("beneficiary", "incoming player"),
				" to place the cue ball and confirm Ready.")
			return

		# Guard against the scene (and this node) being freed mid-await, e.g.
		# a match restart / back-to-menu firing while this coroutine is still
		# waiting on the timer below - without this, get_tree() returns null
		# on resume and crashes with "Cannot call method 'create_timer' on a
		# null value."
		if not is_inside_tree():
			return
		await get_tree().create_timer(1.0).timeout
		if not is_inside_tree():
			return

		second_ball_touched = null
		start_new_turn.emit()


func _is_foul_mismatch(flag: String, actual_value: Variant, ideal_value: Variant) -> bool:
	return FOUL_FLAGS.has(flag) and actual_value != ideal_value


func _commit_foul(flag: String, reason: String) -> void:
	var offender := ""
	if Gamemanager.active_player != null:
		offender = Gamemanager.active_player.name

	# Gamemanager.foul() owns the foul-specific turn transition. It currently
	# delegates to switch_turn(), but keeping this call distinct prevents a foul
	# from silently falling through the normal no-pocket/end-of-inning branch.
	Gamemanager.foul()

	var beneficiary := ""
	if Gamemanager.active_player != null:
		beneficiary = Gamemanager.active_player.name
	# The selected foul may be white_pocketed on a stroke that also pocketed the
	# Eight Ball. EightBallRuleHandler has already ended that match, so deciding
	# ball-in-hand from the selected flag alone would open a placement prompt for
	# a turn that must never start.
	var terminal_eight_ball: bool = ruleset_name == "EightBall" \
			and actual_rulset != null \
			and bool(actual_rulset.ruleset.get("black_pocketed", false))
	last_foul = {
		"reason": reason,
		"flag": flag,
		"offender": offender,
		"beneficiary": beneficiary,
		"ruleset": ruleset_name,
		# The receiving UI/placement controller can use this to enter its
		# ruleset-appropriate cue-ball placement flow. An illegally pocketed
		# black ends the match, so there is no subsequent placement in that case.
		"ball_in_hand": flag != "black_pocketed" and not terminal_eight_ball,
	}
	# Set this before emitting so an immediately responding UI cannot race the
	# Referee and have its confirmation ignored.
	awaiting_ball_in_hand = bool(last_foul["ball_in_hand"])
	SignalBus.foul_committed.emit(last_foul.duplicate())


func _on_ball_in_hand_confirmed(player: String) -> void:
	if not awaiting_ball_in_hand:
		push_warning("Referee: ignoring ball-in-hand confirmation because no placement is pending.")
		return
	var expected_player: String = String(last_foul.get("beneficiary", ""))
	if expected_player.is_empty() or player.strip_edges().to_lower() != expected_player.strip_edges().to_lower():
		push_warning("Referee: ignoring ball-in-hand confirmation for '%s'; waiting for '%s'." % [player, expected_player])
		return
	if Gamemanager.active_player == null \
			or Gamemanager.active_player.name.strip_edges().to_lower() != expected_player.strip_edges().to_lower():
		push_warning("Referee: ball-in-hand beneficiary is not the active player; keeping tracking paused.")
		return

	awaiting_ball_in_hand = false
	second_ball_touched = null
	print("[RULEDBG] Ball in hand confirmed by ", expected_player, "; starting their turn.")
	start_new_turn.emit()


func _describe_turn_result(flag: String, actual_value: Variant, ideal_value: Variant) -> String:
	return rule_handler.describe_turn_result(flag, actual_value, ideal_value)


func _on_first_ball_moved(color: Variant) -> void:
	# A confirmed first movement starts a new stroke.
	second_ball_touched = null
	rule_handler.on_first_ball_moved(color)


func _on_second_ball_moved(color: Variant) -> void:
	rule_handler.on_second_ball_moved(color)


func update_flag(flag, value):
	if actual_rulset != null:
		if actual_rulset.ruleset.has(flag):
			actual_rulset.ruleset[flag] = value
		if flag == "own_pocketed" and value == true:
			multiple_pocketed += 1.0

func award_eight_ball_pot_point() -> void:
	if ruleset_name != "EightBall" or Gamemanager.active_player == null:
		return
	Gamemanager.active_player.score += 1
	print("[RULEDBG] Eight Ball: ", Gamemanager.active_player.name,
		" scored one own-group ball, total=", Gamemanager.active_player.score)
	SignalBus.send_turn_score.emit(Gamemanager.active_player.score)


func _finalize_eight_ball_combo() -> void:
	if ruleset_name != "EightBall" or multiple_pocketed <= 0.0 \
			or Gamemanager.active_player == null:
		return
	check_for_bonus()


func check_for_bonus():
	# The combo multiplier belongs only to the final ranking/performance score.
	# The live Eight-Ball scoreboard uses Player.score and awards one point per
	# confirmed own-group ball. A single pocket is not a combo.
	if multiple_pocketed <= 1.0:
		multiple_pocketed = 0.0
		return
	var bonus_increase = ((multiple_pocketed ** 3.0) / 10.0)
	bonus_increase +=  + 0.1875
	player_bonus_list[Gamemanager.active_player.name] += bonus_increase
	multiple_pocketed = 0.0 # resetting after turn, func gets only called if multiple_pocketed > 0


# Observer runs twice (autoload singleton + scene node under Pool). Pocket
# counting only happens on the SCENE Observer: observer.gd gates the pocket
# re-route on being a child of "Pool", so the autoload's counters stay 0
# forever. This Referee is scene-only and signal-wired to that sibling in
# Main.tscn, so read the counters from the same instance. Falls back to the
# autoload (= old behavior) with a warning if the scene wiring ever changes.
func _get_wired_observer():
	var scene_observer = get_node_or_null("../Observer")
	if scene_observer != null:
		return scene_observer
	push_warning("Referee: scene Observer sibling not found; falling back to autoload Observer (pocket counters may be 0).")
	return Observer


func calculate_score():
	multiple_pocketed += 1.0 #adding the black ball to the calculation
	check_for_bonus()

	var score = 0
	var winning_color = Gamemanager.active_player.own_color
	var combo_bonus = player_bonus_list[Gamemanager.active_player.name]
	var speed_bonus = (40 - turns_played_count)

	if speed_bonus < 0:
		speed_bonus = 0

	match ruleset_name:
		"EightBall":
			var wired_observer = _get_wired_observer()
			var enemy_pocketed_count = 0
			if winning_color == "FULL":
				enemy_pocketed_count = wired_observer.striped_pocketed_count * 2
			elif winning_color == "STRIPED":
				enemy_pocketed_count = wired_observer.full_pocketed_count * 2
			else:
				print("Couldnt identify winning color: " + winning_color)
				return 0
				# (40 + (40 - turns) - (2 * enemy_pocketed) * bonus
			score = (40 + speed_bonus - enemy_pocketed_count) * combo_bonus
		"NineBall":
			score = -1
		"Rotation":
			score = -1
		"Cutthroat":
			score = -1
		"OnePocket":
			score = -1
	SignalBus.send_final_score.emit(score)
	print("SEND_FINAL_SCORE")
	return score


func _on_all_full_pocketed() -> void:
	all_full_pocketed = true


func _on_observer_all_striped_pocketed() -> void:
	all_striped_pocketed = true


func on_ball_pocketed(event: Variant):
	# The rack is whatever was on the table up to the first pocket; lock it
	# here so removing pocketed balls can't be mistaken for the rack shrinking.
	_rack_capturing = false
	# Buffer this pot; who gets HUD credit is decided in compare() once the
	# turn's legality is known (avoids crediting a foul-pot to the shooter).
	var color: String = String(event.get("ballColor", "UNKNOWN"))
	# The helper trays represent scored object balls. A cue-ball scratch is a
	# foul, not a point/icon; unknown labels are quarantined by Observer and are
	# guarded here as well for direct callers.
	var ball_number = colour_to_number(color)
	# The live tracker can report a pocket-only frame after motion blur hid the
	# flight. A real object-ball pot proves that a stroke and object contact
	# occurred, but Observer then has no positions from which to set contact
	# flags. Infer the potted object as the first-contact fallback only when no
	# contact was observed. BLACK is excluded because its legal first-contact
	# status depends on the mode's end-game state.
	if ball_number != null and color != "BLACK" and second_ball_touched == null:
		print("[RULEDBG] Pocket-only shot: inferring cue/object contact from potted ", color)
		rule_handler.on_first_ball_moved("WHITE")
		rule_handler.on_second_ball_moved(color)
	if ideal_ruleset != null and actual_rulset != null \
			and color != "WHITE" and ball_number != null \
			and remaining_balls_numbers.has(ball_number):
		var shooter_name = Gamemanager.active_player.name if Gamemanager.active_player != null else ""
		_pending_potted_this_turn.append({"event": event, "shooter": shooter_name})
	rule_handler.on_ball_pocketed(event)


# The table is physically empty (reported by tracking, not inferred from the
# rack model). For modes that resolve by score at that point (Rotation,
# One Pocket), hand it to the rule handler. Guarded like on_game_started:
# only handlers that define the hook are called, so other modes are unaffected.
func _on_table_cleared() -> void:
	if rule_handler != null and rule_handler.has_method("on_table_cleared"):
		rule_handler.on_table_cleared()


func _on_out_of_bounds() -> void:
	push_warning("Ball off table foul detected")
	update_flag("ball_off_table", true)


func select_ruleset(name) -> bool:
	reset()
	ruleset_name = name

	match name:
		"EightBall":
			ideal_ruleset = EightBallRuleset.new()
			ideal_ruleset.name = "IdealRuleset"
			actual_rulset = EightBallRuleset.new()
			actual_rulset.name = "ActualRuleset"
			rule_handler = EightBallRuleHandlerScript.new(self)
		"NineBall":
			ideal_ruleset = NineBallRuleset.new()
			ideal_ruleset.name = "IdealRuleset"
			actual_rulset = NineBallRuleset.new()
			actual_rulset.name = "ActualRuleset"
			rule_handler = NineBallRuleHandlerScript.new(self)
		"Rotation":
			ideal_ruleset = RotationRuleset.new()
			ideal_ruleset.name = "IdealRuleset"
			actual_rulset = RotationRuleset.new()
			actual_rulset.name = "ActualRuleset"
			rule_handler = RotationRuleHandlerScript.new(self)
		"Cutthroat":
			ideal_ruleset = CutthroatRuleset.new()
			ideal_ruleset.name = "IdealRuleset"
			actual_rulset = CutthroatRuleset.new()
			actual_rulset.name = "ActualRuleset"
			rule_handler = CutthroatRuleHandlerScript.new(self)
		"OnePocket":
			ideal_ruleset = OnePocketRuleset.new()
			ideal_ruleset.name = "IdealRuleset"
			actual_rulset = OnePocketRuleset.new()
			actual_rulset.name = "ActualRuleset"
			rule_handler = OnePocketRuleHandlerScript.new(self)
		_:
			push_warning("select_ruleset: '%s' is not implemented yet." % name)
			ruleset_name = ""
			return false

	self.add_child(ideal_ruleset)
	self.add_child(actual_rulset)

	print("Set actual ruleset to: ", actual_rulset)
	print("Set ideal ruleset to: ", actual_rulset)

	actual_rulset.clear()
	return true


func colour_to_number(colour):
	match colour:
		"YELLOW":
			return 1
		"BLUE":
			return 2
		"RED":
			return 3
		"PURPLE":
			return 4
		"MAROON":
			return 7
		"GREEN":
			return 6
		"ORANGE":
			return 5
		"YELLOW_STRIPE":
			return 9
		"BLUE_STRIPE":
			return 10
		"RED_STRIPE":
			return 11
		"PURPLE_STRIPE":
			return 12
		"MAROON_STRIPE":
			return 15
		"GREEN_STRIPE":
			return 14
		"ORANGE_STRIPE":
			return 13
		"BLACK":
			return 8
