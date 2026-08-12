extends BaseRuleset
class_name NineBallRuleset


func _init() -> void:
	# BaseRuleset defaults to a full 15-ball rack. Nine-Ball must model only
	# balls 1-9 so the Referee's per-game reset and lowest-ball tracking do not
	# retain nonexistent balls 10-15.
	ball_count = 9


# sets the dictionary with keys for nine ball rules 
func _ready() -> void:
	ruleset = {
		"white_first": true,
		"lowest_first": true,
		"white_pocketed": false,
		"pocketed": true,    
		"nine_pocketed": false,
		"ball_off_table": false
	}


# sets all dictionary values to false
func clear() -> void:
	ruleset = {
		"white_first": false,
		"lowest_first": false,
		"white_pocketed": false,
		"pocketed": false,    
		"nine_pocketed": false,
		"ball_off_table": false
	}
