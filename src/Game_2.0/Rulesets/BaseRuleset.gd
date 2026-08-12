# BaseRuleset.gd
class_name BaseRuleset
extends Node

var ruleset: Dictionary = {}

# Below 3 balls, a "more than half the total" win (see RotationRuleHandler)
# degenerates: at 2 balls (total=3, threshold=2) potting the single "2" ball
# wins outright, and at 1 ball there's nothing to rotate. 3 is the smallest
# rack where winning requires combining at least two legal pots.
const MIN_BALL_COUNT := 3

# Number of object balls racked for this mode (1..ball_count). Defaults to a
# full 15-ball rack; the Referee sizes it down for a variable-rack mode
# (Rotation, 3..15) from the balls actually on the table. Every assignment
# site is responsible for not going below MIN_BALL_COUNT (a plain var, no
# setter - a setter that reassigns its own property recurses in GDScript).
var ball_count: int = 15

# needs to be overridden in child classes -> should set all values in the dictionair to false
func clear() -> void:
	pass

func get_ball_numbers() -> Array:
	var numbers: Array = []
	for n in range(1, ball_count + 1):
		numbers.append(n)
	return numbers


# Sum of every racked ball's number (1+2+...+ball_count) - the maximum score
# reachable by pocketing everything. Only meaningful for point-scored modes
# (Rotation); defined here so it's type-safe to query on any BaseRuleset.
func total_points() -> int:
	return ball_count * (ball_count + 1) / 2


# More than half the total point value on the table - the classic Rotation
# "61 out of 120" majority, generalized to whatever rack is in play.
func winning_score() -> int:
	return (total_points() / 2) + 1
