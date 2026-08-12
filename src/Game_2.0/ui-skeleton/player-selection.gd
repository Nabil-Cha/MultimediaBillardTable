extends Control

const SAVE_PATH = "user://players.cfg"
var current_player_selection = 0
var player_one = ""
var player_two = ""
var player_three = "" # Cutthroat only (3-player mode)
var is_cutthroat := false

@onready var playerlist_container = find_child("playerlist").get_node("ScrollContainer/VBoxContainer")
@onready var name_input           = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-left/insert-name-popup/VBoxContainer/name-input")
@onready var confirm_button       = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-left/insert-name-popup/VBoxContainer/confirm-button")
@onready var popup                = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-left/insert-name-popup")

func _ready():
	# Tear down any previous match the moment we land here. This is the single
	# funnel every path to the next match passes through - normal start
	# (game-selection -> here), early abort (helper footer Back -> here) and the
	# win popup's Back-to-Menu (-> here) - so nulling active_player here closes
	# the between-matches window where the Observer's active_player==null gate
	# would otherwise still let false table-setup pocket events score into the
	# old/ended match. clear_players() also frees the stale Player nodes; the
	# clear_players() call in _on_next_pressed() then becomes a harmless no-op.
	Gamemanager.clear_players()
	# Attempt to load saved names; if load fails, simply continue
	if ConfigFile.new().load(SAVE_PATH) != OK:
		print("Warning: could not open save file at %s" % SAVE_PATH)
	load_names()
	# Cutthroat is the only 3-player mode: show the third slot only there.
	# ruleset_name is already set when this scene loads (CarouselMenu calls
	# select_ruleset before routing here); in every other mode the guard is
	# false, the extra nodes stay hidden and the 2-player flow is unchanged.
	var referee = get_tree().get_first_node_in_group("Referee")
	is_cutthroat = referee != null and referee.ruleset_name == "Cutthroat"
	var slot_root = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer")
	slot_root.get_node("MarginContainer2").visible = is_cutthroat
	slot_root.get_node("player-label3").visible = is_cutthroat
	slot_root.get_node("player-selected3").visible = is_cutthroat

func load_names():
	var cfg = ConfigFile.new()
	if cfg.load(SAVE_PATH) != OK:
		return
	var count = int(cfg.get_value("players", "count", 0))
	for i in range(count):
		var name = str(cfg.get_value("players", "%d_name" % i, ""))
		if name != "":
			_add_player_entry(name)

func save_names():
	var cfg = ConfigFile.new()
	cfg.clear()
	var i = 0
	for hbox in playerlist_container.get_children():
		if hbox is HBoxContainer:
			var name_btn = hbox.get_child(0)
			if name_btn is Button:
				cfg.set_value("players", "%d_name" % i, name_btn.text)
				i += 1
	cfg.set_value("players", "count", i)
	if cfg.save(SAVE_PATH) != OK:
		print("Error: failed to save players to %s" % SAVE_PATH)

func _on_back_pressed():
	change_subviewport_content("res://ui-skeleton/scenes/Main/Main.tscn")

func _on_player_button_pressed(button):
	_set_player_name_to_display(button.text)

func _on_next_pressed():
	# If either player is missing, highlight and log
	if player_one == "":
		print("Error: player one not selected")
		get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected").modulate = Color(0.8, 0.2, 0)
	if player_two == "":
		print("Error: player two not selected")
		get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected2").modulate = Color(0.8, 0.2, 0)
	if is_cutthroat and player_three == "":
		print("Error: player three not selected")
		get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected3").modulate = Color(0.8, 0.2, 0)
	# Only proceed if all required players are set (3 for Cutthroat, else 2)
	if player_one != "" and player_two != "" and (not is_cutthroat or player_three != ""):
		# The same name twice breaks every name-keyed system (HUD highlight,
		# player_won matching, rankings): the second same-named node gets
		# auto-renamed to "@Node@...". Refuse to start until the names differ.
		var picked = [player_one, player_two]
		if is_cutthroat:
			picked.append(player_three)
		var seen = {}
		for picked_name in picked:
			if seen.has(picked_name):
				print("Error: players must have different names (got '%s' twice)" % picked_name)
				get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected").modulate = Color(0.8, 0.2, 0)
				get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected2").modulate = Color(0.8, 0.2, 0)
				return
			seen[picked_name] = true

		# Drop the previous match's roster BEFORE re-adding: without this the
		# stale Player nodes stayed in Gamemanager.players and the new match
		# scored into the old players' slots (2026-07-02 One Pocket logs).
		Gamemanager.clear_players()

		Gamemanager.add_player(player_one)
		Gamemanager.add_player(player_two)

		PlayerNames.player_one_name = player_one
		PlayerNames.player_two_name = player_two

		if is_cutthroat:
			# Join order defines the Cutthroat ball groups (P3 -> balls 11-15).
			Gamemanager.add_player(player_three)
			PlayerNames.player_three_name = player_three

		change_subviewport_content("res://ui-skeleton/one-pocket-setup.tscn")

func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	for child in subviewport.get_children():
		child.queue_free()
	var new_scene = load(scene_path).instantiate()
	subviewport.add_child(new_scene)

func _add_player_entry(player_name):
	# Minimal logging when a new player is added
	print("Adding player: %s" % player_name)
	var hbox = HBoxContainer.new()
	var name_btn = Button.new()
	name_btn.text = player_name
	name_btn.pressed.connect(_on_player_button_pressed.bind(name_btn))
	hbox.add_child(name_btn)
	var spacer = Control.new()
	spacer.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	hbox.add_child(spacer)
	var del_btn = Button.new()
	del_btn.text = "X"
	del_btn.pressed.connect(_on_delete_button_pressed.bind(del_btn))
	del_btn.modulate = Color(1, 0, 0)
	hbox.add_child(del_btn)
	playerlist_container.add_child(hbox)

func _on_delete_button_pressed(button):
	# Log which player was deleted before removing
	var name_btn = button.get_parent().get_child(0)
	if name_btn is Button:
		print("Deleting player: %s" % name_btn.text)
	button.get_parent().queue_free()
	await get_tree().process_frame
	save_names()

func _set_player_name_to_display(player_name):
	_set_selected_player(player_name)

func _set_selected_player(player_name):
	if current_player_selection == 0:
		player_one = player_name
		current_player_selection = 1
		var lbl = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected")
		lbl.text = player_name
		lbl.modulate = Color(1, 1, 1)
	elif current_player_selection == 1 or not is_cutthroat:
		# Outside Cutthroat this is always taken after slot 1, preserving the
		# original behavior: slot 2 is overwritten by every further pick.
		player_two = player_name
		if is_cutthroat:
			current_player_selection = 2
		var lbl2 = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected2")
		lbl2.text = player_name
		lbl2.modulate = Color(1, 1, 1)
	else:
		# Cutthroat only: slot 3 is overwritten by every further pick.
		player_three = player_name
		var lbl3 = get_node("MarginContainer/Panel/VBoxContainer/main/HBoxContainer/main-right/VBoxContainer/player-selected3")
		lbl3.text = player_name
		lbl3.modulate = Color(1, 1, 1)

func _on_confirmbutton_pressed():
	var player_name = name_input.text.strip_edges()
	if player_name != "":
		print("Confirmed new name: %s" % player_name)
		_add_player_entry(player_name)
		save_names()
	else:
		print("Warning: attempted to add empty name, ignoring")
	popup.hide()

func _hide_every_popup(node = null):
	if node == null:
		node = get_tree().get_root()
	if node is Popup:
		node.hide()
	for child in node.get_children():
		_hide_every_popup(child)

func _on_add_pressed():
	_hide_every_popup()
	name_input.text = ""
	popup.position = Vector2(300, 300)
	popup.popup()
