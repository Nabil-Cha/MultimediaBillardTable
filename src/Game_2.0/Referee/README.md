# Referee Documentation

This script serves as the referee in the system. It gets events such as a ball being pocketed or a ball moved from the observer and keeps track what happend in the current turn.

## Variables

- `ideal_ruleset : BaseRuleset`  
  Holds the ruleset of the currently selected gamemode with all values of the dictionary set correct for an ideal turn

- `actual _ruleset : BaseRuleset`  
  Holds the ruleset of the currently selected gamemode with all values set for the current turn

- `ruleset_name`  
  Holds the name of the currently selected gamemode/ruleset

- `all_striped_pocketed : bool`  
  Keeps track if all striped balls are pocketed

- `all_full_pocketed : bool`  
  Keeps track if all full balls are pocketed

- `second_ball_touched`  
  Holds the color of the second ball that moved this turn

- `remaining_balls_numbers : Array`  
  Holds all balls in play as their ball number

- `turns_played_count : int`  
  Holds the number of turns that past

- `player_bonus_list : Dictionary`  
  for each player:
  key: player_name 
  value: score_bonus (starts at 1)

- `multiple_pocketed`  
  tracks how often a player pocketed a ball of theirs per turn
  resets every turn

## Signals

- `start_new_turn()`  
  Will be emited when the referee is done comparing and the next turn can be started

- `remove_pocketed_ball(color : String)`  
   locks the pocketed ball from getting moved again

## Functions

- `func _ready() -> void`  
  Is called when the referee is created and fills the remaining_balls_numbers array with the numbers of 1-15. Und connection zum signal Bus.

- `func _on_referee_init_player(name)`  
  initializes player_bonus_list at 1 and for each player who participates in the game

- `func reset()`  
  This function deletes the rulesets and sets all_striped/full_pocketed to false

- `func on_turn_end()`  
  This function is called when the observer notices that the turn ended. It increments the turn count and calls the compare function

- `func compare()`  
  This function compares the actual ruleset with the ideal ruleset and switches the player if necessary. Also the function waits a second bevor emiting the start_new_turn signal and clearing the actual ruleset. This break is necessary to ensure the new turn does not start to early

- `func _on_first_ball_moved(color: Variant) -> void`  
  This function is called when the observer notices the first ball moving. It calls the update_flag function according to the ball color

- `func _on_scond_ball_moved(color: Variant) -> void`  
  This function is called when the observer notices the second ball moving. It calls the update_flag function according to the ball color and ball number. 

- `func update_flag(flag, value)`  
  This function checks if the flag is in the actual ruleset dict. If the flag is in the dict its value gets updated to the value. 
  And updates multiple_pocketed, if flag own_pocketed == true 

- `func check_for_bonus()`  
  updates player_bonus_list, if player turn ends and if multiple_pocketed > 0, 
  with the value of multiple_pocketed and sets multiple pocketed to 0 again

- `func calculate_score()`  
  gets called when a player wins, calls check_for_bonus 
  and calculates the final score

- `func on_ball_pocketed(event: Variant)`  
  This function reacts to the pocket event and updates flags in the actual ruleset dict accordingly.

- `func _on_out_of_bounds() -> void`  
  This function reacts to the out of bounds signal from the observer and sets flags accordingly.

- `func select_ruleset(name)`  
  This function is called when selecting a ruleset. It creates the ideal and the actual ruleset.

- `func colour_to_number(colour)`  
  This function takes in a color as string and returns the corresponding ball number