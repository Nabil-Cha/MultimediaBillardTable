extends BaseRuleset
class_name RotationRuleset


func _ready() -> void:
	ruleset = {
		"white_first": true,
		"lowest_first": true,
		"white_pocketed": false,
		"pocketed": true,
		"ball_off_table": false
	}


# sets all dictionary values to false
func clear() -> void:
	ruleset = {
		"white_first": false,
		"lowest_first": false,
		"white_pocketed": false,
		"pocketed": false,
		"ball_off_table": false
	}
