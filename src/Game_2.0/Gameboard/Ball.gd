class_name Ball extends Area2D

var old_pos: Vector2
var current_pos : Vector2
var difference : Vector2
@export var tolerance : float = 1.0
var moved_this_turn : bool = false

signal starts_moving(ball_name: String)

func _ready():
	current_pos = self.position
	old_pos = self.position

func _physics_process(_delta):
	check_movement()
	send_to_logger()

#checks if the ball is moving. Sends signal if moving. Prolly not working
func check_movement():
	if not moved_this_turn:
		current_pos = self.position
		difference = current_pos.abs() - old_pos.abs()
		difference = difference.abs()
		
		if difference.x > tolerance or difference.y > tolerance:
			starts_moving.emit(str(self.name.to_lower()))
			moved_this_turn = true
		
		old_pos = current_pos

func send_to_logger():
	GameLogger.add_log(self.name,"old_pos", str(old_pos))
	GameLogger.add_log(self.name,"current_pos", str(current_pos))
	GameLogger.add_log(self.name,"difference", str(difference))
	GameLogger.add_log(self.name,"moved_this_turn", str(moved_this_turn))
	
	
	
