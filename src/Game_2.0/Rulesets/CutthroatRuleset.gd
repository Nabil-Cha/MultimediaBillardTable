extends BaseRuleset
class_name CutthroatRuleset


# sets the dictionary with keys for cutthroat rules
# Key INSERTION ORDER matters: Referee.compare() walks the ideal dict in order
# and ends the turn on the FIRST mismatched flag, so every foul flag must come
# before "pocketed" - otherwise a foul shot that also dropped a ball would
# read as a clean continue instead of a foul.
#
# Deliberately NO "white_first" flag (same removal as OnePocketRuleset): the
# Observer marks whichever ball's position changes first as "first moved", so
# every re-rack / scenario teleport produced phantom WRONG_BALL_FIRST fouls
# that stole turns. Cutthroat has no first-contact rule, so the flag carried
# no rule value here anyway.
func _ready() -> void:
	ruleset = {
		"white_pocketed": false,   # scratch
		"ball_off_table": false,
		"self_eliminated": false,  # shooter pocketed their own last ball
		"pocketed": true,          # at least one object ball must drop to keep the inning
	}


# sets all dictionary values to false
func clear() -> void:
	ruleset = {
		"white_pocketed": false,
		"ball_off_table": false,
		"self_eliminated": false,
		"pocketed": false,
	}
