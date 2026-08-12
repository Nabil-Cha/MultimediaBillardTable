# Ranking Documentation

This document explains how the ranking system works in your Godot game.

## Overview

Each game mode has its own leaderboard, which displays the top 5 players sorted by highest score.

## Ranking File

The leaderboard data is stored in a file located at:
```
user://ranking.json
```

The names of the game modes in the ranking file must match those defined in the rulesets.
These names are set in the [CarouselMenu.gd](../ui-skeleton/scenes/CarouselMenu/CarouselMenu.gd), 
specifically in the [_on_button_select_pressed()](../ui-skeleton/scenes/CarouselMenu/CarouselMenu.gd?ref_type=heads#L249) function.
The [default_ranking.json](./default_ranking.json) file uses and initializes the correct game mode names accordingly.

## Why `user://`

Godot restricts file writing to the `user://` path at runtime. This ensures the game can read and write leaderboard data during gameplay.

## Initilization

At startup, the game checks for the existence of `ranking.json`. If the file doesn't exist, it is automatically created using the template file:
[default_ranking.json](./default_ranking.json)


This default file provides the initial structure and default values for the rankings.

## Updating the Default Ranking

If you make changes to [default_ranking.json](./default_ranking.json) and want them to apply in-game:

1. Delete the existing `user://ranking.json` file.
2. Restart the game.

This will trigger the game to recreate the file based on the updated [default_ranking.json](./default_ranking.json). 
File creation logic can be found in [CarouselMenu.gd](../ui-skeleton/scenes/CarouselMenu/CarouselMenu.gd).

## Display logic

- The leaderboard displays up to five player names.
- Entries are sorted by score, from highest to lowest.

## How to Save a Score

To save a score to the leaderboard, use the [add_entry](./ranking_manager.gd?ref_type=heads#L7) 
function provided by the [RankingManager](./ranking_manager.gd) script:
```
func add_entry(mode: String, player_name: String, score: int)
```

### Prameters:

- **mode**: The name of the game mode. This must match a game mode defined in `ranking.json`.

- **player_name**: The name of the player (any custom string).

- **score**: The score to be saved.

### Behavior:

- If `score` is **positive**, the game adds the entry directly to the leaderboard for the specified mode.

- If `score` is **negative**, the system enters increment mode, which is used for tracking win counts. In this mode:
	- If the player already exists in the specified game mode, their existing score is increased by 1.
	- If the player does not exist yet, a new entry is created with a score of 1.


### Example:
#Adds a score of 120 for player "Alice" in the "EightBall" mode
```
RankingManager.add_entry("EightBall", "Alice", 120)
```
Increments win count for player "Bob" in the "Rotation" mode
```
RankingManager.add_entry("Rotation", "Bob", -1)
```

## How a Score is Calcucalted
Currently only **8 Ball** has a custom scoring method. **9 Ball** and **Rotation** use the increment method.

You can find detailed explanations in the respective files:

- [8 Ball](./8-Ball-Ranking/README.md)
- [9 Ball](./9-Ball-Ranking/README.md)
- [Rotation](./Rotation-Ranking/README.md)