extends Control

# Note: Rotation rack size (3..15) is NOT configured here - the Referee sizes
# it automatically from the balls actually on the table at game start (see
# Referee._on_rack_observed). To play a smaller rack, rack fewer balls (in the
# simulation, that's the sim window's own mode keys; on the real table, just
# rack fewer balls).


# Preparation gate ("Vorbereitungsphase"): the camera reports a pocketed ball
# only after ~2s of missing frames, so a candidate born during rack setup can
# fire AFTER the start click and contaminate the fresh match (false pocketed
# balls with zero shots taken). The start button therefore stays locked until
# the pipeline has been provably quiet: 3s > 2s camera latency means anything
# that has not arrived by then does not exist. Events arriving while we wait
# are discarded for free by the existing active_player==null gate
# (observer.gd). Design: local-notes/bug-fix/False-Ball-Pocketed-Event-2026-07-16.md §6
const POCKET_QUIET_MS := 3000

@onready var _start_button: Button = get_node("MarginContainer/Panel/VBoxContainer/footer/Start-Anyway-Button")
var _start_button_default_text: String = ""

# Breaker pocket choice (One Pocket only, WPA 12.3): player 1 - the breaker -
# picks their foot pocket before the match, the opponent gets the other one.
# Built in code so the shared setup scene file stays untouched for the other
# modes (same approach as CarouselMenu's "mode unavailable" label).
var _pocket_picker: OptionButton = null


func _ready():
	if _start_button != null:
		_start_button_default_text = _start_button.text
	var ref = get_tree().get_first_node_in_group("Referee")
	if ref != null and ref.ruleset_name == "OnePocket" \
			and ref.rule_handler != null and ref.rule_handler.has_method("set_breaker_pocket"):
		_build_pocket_picker(ref)


# Polling instead of a timer: the quiet window must restart whenever another
# event trickles in, and comparing against the latest stamp does that for free.
func _process(_delta):
	if _start_button == null:
		return
	var quiet := _pipeline_quiet()
	_start_button.disabled = not quiet
	_start_button.text = _start_button_default_text if quiet else "Preparing table..."


# Quiet = no non-empty pocket-event frame for POCKET_QUIET_MS (or never one).
# DataReceiver stamps at the source, before any game-state gate.
func _pipeline_quiet() -> bool:
	var last: int = DataReceiver.last_pocket_event_ms
	return last < 0 or Time.get_ticks_msec() - last >= POCKET_QUIET_MS


func _build_pocket_picker(ref) -> void:
	var row := HBoxContainer.new()
	row.name = "BreakerPocketRow"
	row.alignment = BoxContainer.ALIGNMENT_CENTER
	row.add_theme_constant_override("separation", 16)

	var label := Label.new()
	label.text = "Player 1 (breaker) pocket:"
	label.add_theme_font_size_override("font_size", 28)
	row.add_child(label)

	_pocket_picker = OptionButton.new()
	_pocket_picker.add_theme_font_size_override("font_size", 28)
	# The two foot-rail corner pockets, item id = canonical pocket id (see
	# OnePocketRuleHandler.TARGET_POCKETS / docs/Tracking-to-Game-Data-Contract.md).
	for pocket_id in OnePocketRuleHandler.TARGET_POCKETS:
		_pocket_picker.add_item(OnePocketRuleHandler.POCKET_NAMES.get(pocket_id, str(pocket_id)), pocket_id)
	# Re-entering this screen (Back / new match) keeps the previous choice.
	_pocket_picker.select(_pocket_picker.get_item_index(ref.rule_handler.target_pockets[0]))
	_pocket_picker.item_selected.connect(func(index: int):
		ref.rule_handler.set_breaker_pocket(_pocket_picker.get_item_id(index)))
	row.add_child(_pocket_picker)

	var vbox = $MarginContainer/Panel/VBoxContainer
	vbox.add_child(row)
	vbox.move_child(row, 1)  # directly under the "Prepare the table" header


func _on_start_anyway_button_pressed():
	# Belt and suspenders: the button is disabled while the pipeline is noisy,
	# but re-check in case of a programmatic press or a same-frame event.
	if not _pipeline_quiet():
		print("Match start blocked: camera pipeline not quiet yet (preparation phase).")
		return
	var ref = get_tree().get_first_node_in_group("Referee")
	if ref != null and (ref.ideal_ruleset == null or ref.actual_rulset == null):
		print("No ruleset selected before match start; defaulting to EightBall.")
		ref.select_ruleset("EightBall")

	Gamemanager.game_start()
	# Look up the Referee and pick the helper-screen path
	var scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen.tscn"
	if ref != null and ref.ruleset_name == "NineBall":
		scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen-nine-ball.tscn"
	elif ref != null and ref.ruleset_name == "Cutthroat":
		scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen-cutthroat.tscn"
	elif ref != null and ref.ruleset_name == "OnePocket":
		scene_path = "res://ui-skeleton/scenes/HelperScreen/helper-screen-one-pocket.tscn"
		
	change_subviewport_content(scene_path)

	#var interface = get_tree().get_root().get_node("/root/Pool/StartSubViewport/MenuWindowScene")
	#interface.visible = false
	

func _on_back_button_pressed():
	change_subviewport_content("res://ui-skeleton/player-selection.tscn")

func change_subviewport_content(scene_path):
	var subviewport = get_parent()
	print("instantiate")
	# Free all children of the SubViewport
	for child in subviewport.get_children():
		child.queue_free()
	# Wait for the next frame to ensure all children are freed
	#await get_tree().process_frame
	# Instantiate and add the new scene
	
	var new_scene = load(scene_path).instantiate()
	
	subviewport.add_child(new_scene)
