extends Node
var players :Array = []
var active_player : Player
# Roster snapshot in ORIGINAL JOIN ORDER, taken by game_start() before it pops
# active_player out of `players`. reset_data_flow() rebuilds from this: Cutthroat
# and One Pocket map ball groups/pockets from the game_started payload order,
# so restoring a rotated order would silently remap groups on a restart.
var _match_roster : Array = []

func send_to_logger():
	GameLogger.add_log(self.name,"players",str(players))

func _physics_process(_delta):
	send_to_logger()


func add_player(player_name : String):

#	for existing_player  in players:
#		if existing_player .name == player_name:
#			print("Spieler mit dem Namen '%s' existiert bereits." % player_name)
#			return

			var player = Player.new()
			player.name = player_name
			player.player_name = player_name
			self.add_child(player)
			players.push_back(player)


# Drops every Player node from the previous match. Without this the roster
# accumulated across "Back to menu" restarts: re-added players collided with
# the stale same-named nodes, Godot auto-renamed them to "@Node@...", and the
# next match ran with the OLD players in the scoring slots (confirmed in the
# 2026-07-02 One Pocket test logs). Called by player-selection right before it
# re-adds the picked names.
# remove_child before queue_free: queue_free alone defers the delete to the
# end of the frame, so a same-named player added in this same frame would
# still collide and get auto-renamed - the exact bug this fixes.
func clear_players():
	for player in players:
		if is_instance_valid(player):
			if player.get_parent() == self:
				remove_child(player)
			player.queue_free()
	players.clear()
	# active_player was popped out of the array, so the loop above missed it.
	# Nulling it also makes the Observer ignore stray pocket events between
	# matches (it guards on active_player == null).
	if active_player != null and is_instance_valid(active_player):
		if active_player.get_parent() == self:
			remove_child(active_player)
		active_player.queue_free()
	active_player = null
	# The restart snapshot points at the same nodes that were just freed - a
	# later reset_data_flow() must not resurrect a dead roster.
	_match_roster.clear()

func game_start():
	#Calles from UI
	# Snapshot for reset_data_flow() BEFORE the pop below shrinks `players`.
	_match_roster = players.duplicate()
	SignalBus.game_started.emit(players.duplicate())
	for player in players:
		SignalBus.init_player.emit(player.name)
		# Reset here (before the pop) so ALL players are covered - Player nodes
		# persist on this autoload across matches, and a stale true from a
		# previous Cutthroat match would wrongly skip turns in the next game.
		player.is_eliminated = false
		player.score = 0
	active_player = players.pop_front()
	#var rule = players[active_player.name.to_lower()].get_children()
	active_player.is_on_turn = true
	print("Game has started...")
	print("active player: ", active_player.name)
	SignalBus.activePlayer_changed.emit(active_player.name)

# "Reset Data Flow" (R key): restart the current match with the same mode and
# players. Recovery for false pocket events fired by table setup AFTER
# game_start() - a slipped-through event has already mutated Referee/handler/
# tray state, so only the full start path (the game_started reset chain plus a
# fresh helper screen, see Gameboard._request_data_flow_reset) puts every mode
# back into a consistent state.
# Design: local-notes/bug-fix/False-Ball-Pocketed-Event-2026-07-16.md
# NOTE: game_start() pops active_player out of `players` and never puts it
# back, so a plain second game_start() would shrink the roster and skip the
# previous active player's score reset - hence the snapshot restore.
func reset_data_flow() -> bool:
	if _match_roster.is_empty():
		print("Reset Data Flow ignored: no match has been started yet.")
		return false
	for player in _match_roster:
		# clear_players() empties the snapshot, so freed nodes should be
		# unreachable here - guard anyway rather than restart a dead roster.
		if not is_instance_valid(player):
			print("Reset Data Flow ignored: previous roster is no longer valid.")
			return false
	players = _match_roster.duplicate()
	for player in players:
		# game_start() only flags the new active player; without this the
		# previously active player would keep a stale is_on_turn = true.
		player.is_on_turn = false
		# A fresh start builds NEW Player nodes (own_color = "NONE"); this path
		# reuses them. Without this reset the old Eight-Ball group assignment
		# sticks AND set_color()'s duplicate-guard blocks reassignment in the
		# new match, so both players would silently keep their old groups.
		player.own_color = "NONE"
	active_player = null
	print("Reset Data Flow: restarting match with the same players...")
	game_start()
	return true

func foul():
	print("Foul detected. Switching turn.")
	switch_turn()

func no_foul():
	pass #TODO

func switch_turn():
	var previous_player = active_player.name
	print("Turn ended for player: ", previous_player, " color: ", active_player.own_color)
	
	active_player.is_on_turn = false
	players.push_back(active_player)

	active_player = players.pop_front()
	# Cutthroat: eliminated players stay in the rotation queue but never take
	# a turn. is_eliminated is false for every player in every other mode
	# (only CutthroatRuleHandler sets it; game_start resets it), so this loop
	# body is unreachable outside Cutthroat. The bound guards against the
	# pathological everyone-eliminated state.
	var skip_attempts = players.size() + 1
	while active_player.is_eliminated and skip_attempts > 0:
		players.push_back(active_player)
		active_player = players.pop_front()
		skip_attempts -= 1
	active_player.is_on_turn = true
	
	var next_player = active_player.name
	print("Turn starts for player: ", next_player, " color: ", active_player.own_color)
	SignalBus.activePlayer_changed.emit(next_player)
	
	'for player_name in players.keys():
		if players[player_name].is_on_turn:
			previous_player = player_name
	
	for player_name in players.keys():
		players[player_name].is_on_turn = not players[player_name].is_on_turn
	
	for player_name in players.keys():
		if players[player_name].is_on_turn:
			next_player = player_name'

func set_color(color):
	for player in players:
		if player.own_color == color:
			return
	
	active_player.own_color = color
	SignalBus.player_color.emit(active_player.name, active_player.own_color)
	
	if players.size() == 1:
		if color == "FULL":
			players.front().own_color = "STRIPED"
		else:
			players.front().own_color = "FULL"
