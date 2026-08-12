extends Control

func _ready():
	load_ranking()

func _on_back_button_pressed():
	change_subviewport_content("res://ui-skeleton/scenes/CarouselMenu/CarouselMenu.tscn")

func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	# Free all children of the SubViewport
	for child in subviewport.get_children():
		child.queue_free()
	# Instantiate and add the new scene
	var new_scene = load(scene_path).instantiate()
	subviewport.add_child(new_scene)

func load_ranking():
	var ranking_list = $MarginContainer/Panel/VBoxContainer/main/RankingList

	var players = RankingManager.load_entries("EightBall")
	
	if not players:
		return

	for i in range(5):
		var entry_node = ranking_list.get_node("Entry%d" % i)
		var name_label = entry_node.get_node("NameLabel")
		var score_label = entry_node.get_node("ScoreLabel")

		if i < players.size():
			name_label.text = players[i]["name"]
			score_label.text = str(int(players[i]["score"]))
		else:
			name_label.text = "-"
			score_label.text = "-"
