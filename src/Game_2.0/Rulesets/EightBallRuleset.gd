extends BaseRuleset
class_name EightBallRuleset


# sets the dictionary with keys for eight ball rules 
func _ready() -> void:
	ruleset = {
		"white_first": true,
		"own_first": true,
		"white_pocketed": false,
		"own_pocketed": true,    
		"black_pocketed": false,
		"ball_off_table": false
	}


# sets all dictionary values to false
func clear() -> void:
	ruleset = {
		"white_first": false,
		"own_first": false,
		"white_pocketed": false,
		"own_pocketed": false,    
		"black_pocketed": false,
		"ball_off_table": false
	}
