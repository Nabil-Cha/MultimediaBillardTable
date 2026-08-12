extends BaseRuleset
class_name OnePocketRuleset


# sets the dictionary with keys for One Pocket rules
# Key INSERTION ORDER matters: Referee.compare() walks the ideal dict in order
# and ends the turn on the FIRST mismatched flag, so every foul flag must come
# before "own_pocket_scored" - otherwise a foul shot that also dropped a ball
# into the shooter's pocket would read as a clean continue instead of a foul.
#
# Deliberately NO "white_first" flag (2026-07-02 log audit): the Observer marks
# whichever ball's position changes first as "first moved", so every re-rack /
# scenario teleport produced phantom WRONG_BALL_FIRST fouls that stole turns,
# and - because white_first sat before white_pocketed - masked the scratch
# penalty. One Pocket has no first-contact rule, so the flag carried no rule
# value here anyway.
func _ready() -> void:
	ruleset = {
		"white_pocketed": false,    # scratch
		"ball_off_table": false,
		"own_pocket_scored": true,  # a ball must drop into the shooter's own pocket to keep the inning
	}


# sets all dictionary values to false
func clear() -> void:
	ruleset = {
		"white_pocketed": false,
		"ball_off_table": false,
		"own_pocket_scored": false,
	}
