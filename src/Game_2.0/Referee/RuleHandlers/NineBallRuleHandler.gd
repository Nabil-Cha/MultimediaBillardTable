class_name NineBallRuleHandler
extends "res://Referee/RuleHandlers/BaseRuleHandler.gd"

# --- Same-stroke facts that SURVIVE actual_rulset.clear() (2026-07-13) ---
# On the real table the 9's pocket event can arrive in a late pocket-only
# frame, AFTER on_turn_end() already ran for the stroke and after compare()'s
# deferred actual_rulset.clear() wiped the ruleset flags (confirmed in a live
# session 2026-07-13: the rack never ended). The rack outcome is therefore
# decided from these handler-level copies, never from the wipeable flags alone.
var _nine_pocketed_stroke: bool = false
var _scratched_stroke: bool = false
# True from a turn ending until the NEXT stroke's first confirmed movement.
# A pocket event landing in this window belongs to the stroke that just ended
# (balls cannot drop without having been moved), so a 9 in this window must
# re-trigger the win/loss decision that on_turn_end() already missed.
var _awaiting_next_stroke: bool = false
# Shooter of the most recently ended turn. compare() may have switched
# Gamemanager.active_player by the time a late 9 event arrives, so the
# deferred decision must not read active_player again.
var _last_shooter_name: String = ""
var _decision_pending: bool = false
var _rack_decided: bool = false
# Grace before the win/loss call, so a same-stroke scratch event that arrives
# AFTER the 9-ball event (same late-frame race as above, other ball) is still
# counted. Matches the 1s cadence compare() already uses between turns.
const RACK_DECISION_GRACE_SEC := 1.0


# Referee calls this on game_started (guarded by has_method, same pattern as
# Cutthroat's hook): a rematch must not inherit stroke facts or a decided rack.
func on_game_started(_players) -> void:
	_nine_pocketed_stroke = false
	_scratched_stroke = false
	_awaiting_next_stroke = false
	_last_shooter_name = ""
	_decision_pending = false
	_rack_decided = false


# First confirmed movement = a new stroke is underway: pocket events from here
# on belong to it, so the previous stroke's facts are dropped. Keep them if a
# rack decision is already scheduled - those facts belong to the stroke being
# decided and the grace timer is about to consume them.
func on_first_ball_moved(color: Variant) -> void:
	super.on_first_ball_moved(color)
	if not _decision_pending:
		_nine_pocketed_stroke = false
		_scratched_stroke = false
	_awaiting_next_stroke = false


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
		_scratched_stroke = true
		SignalBus.rule_message.emit(referee.FOUL_CUE_BALL_POCKETED)

	if referee.colour_to_number(color) == 9:
		referee.update_flag("nine_pocketed", true)
		_nine_pocketed_stroke = true
		if _awaiting_next_stroke and not _rack_decided and not _decision_pending:
			# Late pocket-only frame: the 9 dropped on the stroke that already
			# ended - on_turn_end() has run and will not run again for it, and
			# the flag set above is about to be (or already was) wiped by the
			# deferred actual_rulset.clear(). Decide the rack from here instead.
			print("[RULEDBG] 9 pocketed AFTER turn end (late frame) - scheduling rack decision for ", _last_shooter_name)
			_schedule_rack_decision()

	_after_pocket(color)


# Called once per turn from Referee.on_turn_end(), after every pocket event
# ALREADY RECEIVED for the shot has been processed. The win/loss call itself
# is deferred by RACK_DECISION_GRACE_SEC (see _schedule_rack_decision) so a
# same-shot scratch event arriving after the 9-ball event - even slightly
# after turn end - is never missed; a 9 event arriving after turn end is
# caught by the late-frame path in on_ball_pocketed above.
# Official 9-ball rule: the 9 wins only on a LEGAL shot (lowest ball struck
# first AND no scratch). This rig cannot reliably detect first-contact order -
# the tracker often only reports the pot, not which object ball moved first -
# so requiring lowest_first here made the 9 unwinnable in practice (see commit
# bb7f1289). We keep the scratch check (reliably detected) and drop the
# first-contact check from the WIN gate only; lowest_first still flags a foul
# for turn switching via compare() when the 9 does not drop.
# Returns true if the match ended (or a rack decision is pending) this turn -
# Referee then skips the normal compare()/switch_turn flow.
func on_turn_end() -> bool:
	# A decision for an earlier stroke is pending or already made: do not
	# recapture the shooter (a late pocket event can fake one extra
	# turn_ending after the turn switched - the pending decision belongs to
	# the PREVIOUS shooter) and do not run compare() underneath it.
	if _decision_pending or _rack_decided:
		return true

	# Captured BEFORE compare() can switch_turn(): if the 9's pocket event
	# arrives late, this is the player the rack outcome belongs to.
	_last_shooter_name = Gamemanager.active_player.name
	_awaiting_next_stroke = true

	if not (_nine_pocketed_stroke or referee.actual_rulset.ruleset.get("nine_pocketed", false)):
		return false

	var hit_lowest_first: bool = referee.actual_rulset.ruleset.get("lowest_first", false)
	print("[RULEDBG] 9 pocketed -> lowest_first=", hit_lowest_first, " scratch=", _stroke_scratched(),
			" - deciding rack in ", RACK_DECISION_GRACE_SEC, "s (grace for a same-stroke scratch event)")
	_schedule_rack_decision()
	return true


# Scratch state of the stroke under decision: the handler-level fact survives
# actual_rulset.clear(); the ruleset flag covers the pre-clear window.
func _stroke_scratched() -> bool:
	if _scratched_stroke:
		return true
	if referee.actual_rulset != null and is_instance_valid(referee.actual_rulset):
		return referee.actual_rulset.ruleset.get("white_pocketed", false)
	return false


# Single funnel for ending the rack, shared by the normal order (9 seen
# before turn end) and the late-frame order (9 event after turn end). The
# grace wait gives a same-stroke scratch event that is still in flight time
# to land before the win/loss call.
func _schedule_rack_decision() -> void:
	if _decision_pending or _rack_decided:
		return
	_decision_pending = true
	_decide_rack_after_grace()


func _decide_rack_after_grace() -> void:
	var tree = referee.get_tree()
	if tree == null:
		# Referee left the scene tree (teardown) - nobody left to decide for.
		_decision_pending = false
		return
	await tree.create_timer(RACK_DECISION_GRACE_SEC).timeout
	_decision_pending = false
	# Stale coroutine guards: rack already decided, or the mode was switched
	# during the grace (select_ruleset replaced the handler).
	if _rack_decided or referee.rule_handler != self:
		return
	_rack_decided = true

	var shooter := _last_shooter_name
	if shooter == "" and Gamemanager.active_player != null:
		shooter = Gamemanager.active_player.name

	if not _stroke_scratched():
		print("Nine Ball win for ", shooter)
		_register_win(shooter)
		return

	# Scratch on the stroke that pocketed the 9: officially the 9 would be
	# respotted (WPA 2.5), but this table cannot return a ball to play
	# (docs/GameMode/physical-table-limitations.md, "Spotting") and 9-Ball is
	# not play-to-clear, so the 9 is permanently gone and the rack would
	# silently become unwinnable (match hangs). Deliberate terminal outcome
	# instead: the fouling player loses the rack immediately - the opponent
	# wins. Mirrors the 8-Ball scratch-on-8 loss declaration.
	print("Nine Ball loss: 9 pocketed on a scratch - no spotting on this table, rack ends.")
	print("Player lost: ", shooter)
	SignalBus.player_lost.emit(shooter)


func _register_win(winner_name: String) -> void:
	RankingManager.add_entry(referee.ruleset_name, winner_name, referee.calculate_score())
	SignalBus.player_won.emit(winner_name)
