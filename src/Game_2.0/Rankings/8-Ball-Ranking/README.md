# 8-Ball Ranking Score Documentation

This document explains how the ranking score of the 8-Ball Score gets calculated.

## Overview

Each game mode has its own score calculation. There are Gamemodes with incremental scores, which increase with every win and there are Gamemodes with Highscores, which calculates a score for every win individually.
8-Ball uses Highscores.

## Referee File

The calculation happens in the Referee.gd file and only if black doesnt get pocketed by the wrong player.

```
RankingManager.add_entry(ruleset_name, Gamemanager.active_player.name, calculate_score())
```

## calculate_score()

Gets called max once per game at the end as described above and calculates the score as following:

```
score = (40 + speed_bonus(=40 - numb of played turns, cant be less than 0) - (enemy_pocketed_count * 2)) * combo_bonus 
```

The base score is everything except the combo-bonus and will be somewhere between 26 and 80.
The combo_bonus increases with every ball pocketed and gets exponentially higher the more balls get pocketed in the same turn.

## combo_bonus aka player_bonus_list

The value gets stored for each player in the player_bonus_list Dictionary and is initialized with a value of 1 at the start of the game.

## multiple_pocketed

Every time a player pockets a ball of their own color multiple pocketed gets incremented (this way the player combo_bonus doesnt increase when all ball of his gets pocketed by the enemy):

```
if flag == "own_pocketed" and value == true:
    multiple_pocketed += 1.0
```

## check_for_bonus()

When a players turn ends and multiple_pocketed > 0, check_for_bonus() gets called.
This is where the exponential increase gets applied:

```
bonus = (multiple_pocketed ^ 3) / 10 + 0.1875
```

This calculation has been made with the purpose of possible highscore that can get extremly high in mind.

The bonus value gets then added to the value of player_bonus_list for the according player.
And multiple pocketed gets set to 0 again.