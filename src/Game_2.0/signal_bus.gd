extends Node

#This Script allows for easy Signal Communication throughout different Scenes
signal game_started(players)
signal activePlayer_changed(active_player_name)
signal display_pottedball(potted_ball)
signal player_color(player: String, color: String)
signal display_rgb(rbg : Array)
signal player_won(player: String)
signal player_lost(player: String)
signal player_draw(score: int)
signal rack_observed(colors: Array)
signal table_cleared()
signal rule_message(message: String)
# Emitted once when Referee adjudicates a foul at turn end. The payload is a
# snapshot with: reason, flag, offender, beneficiary, ruleset, and
# ball_in_hand. Consumers should use this (rather than parsing rule_message)
# for foul UI, foul counts, and cue-ball-placement workflows.
signal foul_committed(foul: Dictionary)
# Emitted by the ball-in-hand UI after the named incoming player has placed
# the cue ball and confirmed it is stationary. Referee validates the player
# before releasing Observer from its turn-handover waiting state.
signal ball_in_hand_confirmed(player: String)
signal init_player(player: String)
signal send_turn_score(score: int)
signal send_final_score(score: int)
# Cutthroat (emitted by CutthroatRuleHandler; inert in every other mode)
signal player_eliminated(player: String)
signal cutthroat_balls_updated(remaining_per_group: Array)
# One Pocket (emitted by OnePocketRuleHandler; inert in every other mode).
# scores/target_pockets are indexed by player join order.
signal one_pocket_state_updated(scores: Array, target_pockets: Array)

func _ready():
	game_started.connect(func(players):
		print("game_started")
		print("players: ", players.map(func(player): return player.name))
	)
