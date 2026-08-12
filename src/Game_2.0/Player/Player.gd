class_name Player extends Node

var player_name : String
var is_on_turn : bool
var own_color
var score: int = 0
# Cutthroat only: set by CutthroatRuleHandler when this player's ball group is
# gone; skipped in Gamemanager.switch_turn. Always false in every other mode.
var is_eliminated: bool = false


func _ready() -> void:
	own_color = "NONE"
