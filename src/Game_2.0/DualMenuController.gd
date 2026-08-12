extends Node2D

var start_menu_window = preload("res://WindowScenes/MenuWindowScene.tscn")

# Called when the node enters the scene tree for the first time.
func _ready():
	# Set to allow subwindows OUTSIDE the main window
	get_viewport().set_embedding_subwindows(false)
	
	# Create a new window
	#var my_start_menu_window = Window.new()
	#my_start_menu_window.set_size(Vector2(800, 800))
	#my_start_menu_window.move_to_center()
	#my_start_menu_window.visible = true
	#my_start_menu_window.title = "Main Menu"
	
	# Create a SubViewport to hold the scene
	var subviewport = SubViewport.new()
	subviewport.size = Vector2(800, 800)
	subviewport.name = "StartSubViewport"
	self.add_child(subviewport)

	# Instantiate the menu scene into the SubViewport
	var menu_instance = start_menu_window.instantiate()
	subviewport.add_child(menu_instance)
	menu_instance.title = "Interface"
	#menu_instance.size = Vector2(1024, 600)
	menu_instance.size = Vector2(1024, 600) # actual maximum resolution of touchscreen interface
	print(menu_instance.get_path())
	# Add the window to the scene tree
	#subviewport.add_child(my_start_menu_window)

# Called every frame. 'delta' is the elapsed time since the previous frame.
func _process(_delta):
	pass

func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	# Free all children of the SubViewport
	for child in subviewport.get_children():
		child.queue_free()
	# Wait for the next frame to ensure all children are freed
	await get_tree().process_frame
	# Instantiate and add the new scene
	var new_scene = load(scene_path).instantiate()
	subviewport.add_child(new_scene)
