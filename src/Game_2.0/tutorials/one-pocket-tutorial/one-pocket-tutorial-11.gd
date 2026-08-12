extends Control


# Called when the node enters the scene tree for the first time.
func _ready():
	pass # Replace with function body.


# Called every frame. 'delta' is the elapsed time since the previous frame.
func _process(delta):
	pass


func _on_back_button_pressed():
	change_subviewport_content("res://ui-skeleton/scenes/CarouselMenu/CarouselMenu.tscn")


func _on_previous_button_pressed():
	change_subviewport_content("res://tutorials/one-pocket-tutorial/one-pocket-tutorial-10.tscn")
	pass # Replace with function body.


func _on_next_button_pressed():
	change_subviewport_content("res://tutorials/one-pocket-tutorial/one-pocket-tutorial-1.tscn")
	pass # Replace with function body.

func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	# Free all children of the SubViewport
	for child in subviewport.get_children():
		child.queue_free()
	# Wait for the next frame to ensure all children are freed
	#await get_tree().process_frame
	# Instantiate and add the new scene
	var new_scene = load(scene_path).instantiate()
	subviewport.add_child(new_scene)
