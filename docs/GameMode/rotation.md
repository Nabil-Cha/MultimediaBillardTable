# Rotation Mode Documentation

## Overview

**Rotation** is a points-based billiard game mode implemented in `src/Game_2.0`. This document explains the gameplay rules, turn mechanics, scoring, and the implementation updates that were made to make Rotation fully playable in both simulation and real-table tracking.

---

## Game Objective

- Each player takes turns shooting.
- On every shot, the **cue ball must first contact the lowest-numbered ball remaining on the table**.
- Each ball is worth its own number (e.g., 5-ball = 5 points, 12-ball = 12 points, etc.).
- Any balls pocketed on a legal shot count toward the current player’s score, including combination or carom shots (multiple balls pocketed in a single stroke).
- The player with the **highest score when all balls have been cleared** wins the game.

---

## Setup Rules

### Rack Configuration

- Rotation can be played with **3 to 15 balls**:
  - Minimum: 3 balls (rack must have at least 3 for meaningful play)
  - Maximum: 15 balls (full standard rack)
- The **rack size automatically adapts** to the number of balls placed on the table.

### Scoring Parameters

- **Maximum score** is the sum of all ball numbers in play:
  - 3 balls → 6 points  
  - 15 balls → 120 points
- Each ball’s value is equal to its number.
- Combination pockets count all balls legally pocketed in a shot.

---

## Turn Mechanics

1. **Legal Shot**
   - The cue ball first contacts the lowest-numbered ball on the table.
   - All balls pocketed on that shot are added to the player’s score.
   - The player **keeps the turn** after pocketing at least one ball.

2. **Foul**
   - Hitting the wrong first ball (not the lowest)  
   - Pocketing the cue ball (scratch)  
   - Balls falling off the table  
   - No points awarded, and the turn passes to the other player.

3. **Turn Ending**
   - If the player pockets **no balls** during their shot, the turn passes to the opponent.
   - Legal pockets allow the player to continue shooting.

---

## Break Shot Rules

- The **1-ball must be at the front** of the rack.
- Breaking the rack is like any other shot: first contact must be the lowest ball (1-ball in standard setup).
- Any combination pockets on the break are counted if the first contact is legal.

---

## Match End Conditions

- The match continues until **all balls are cleared from the table**.
- **Winning by score:**  
  - Player with the higher score wins.
  - Player reaching or exceeding **61 points** on a full 15-ball rack is declared the winner immediately.
- **Tie:**  
  - If players have an equal score when all balls are cleared, a tie-breaker is awarded to the **last player who legally pocketed a ball**.
  - If no legal pockets occurred, the match is recorded as a draw.
- Results are displayed on the in-game screen (win/draw popup) and recorded in the mode’s ranking.

---

## Special Cases

- **Combination / carom pockets:** If the cue ball hits the lowest-numbered ball first and multiple balls fall, all pocketed balls count toward the score.
- **Legal first contact:** Only the first object ball hit matters for legality; subsequent balls in the shot are scored normally.
- **Fouls during a shot:** If a foul occurs on the shot, all pending points from that shot are discarded.

---

## Debug and Testing

- Press **Ctrl+D** during a match to toggle a live debug overlay.
- Debug overlay displays:
  - Detected rack
  - Current scores
  - Maximum possible score
  - Internal rule state (first-ball legality, potted balls, etc.)
- The mode can be tested in **simulation** or with the **real camera-tracked table**.

---

## Implementation Fixes

Since the initial implementation, Rotation mode has been corrected to:

1. Display scores and potted balls correctly under the right player.
2. Correctly enforce **lowest-numbered ball first contact**.
3. Count **combination pockets** properly.
4. Automatically adapt to any rack size (3–15 balls).
5. End the match correctly when all balls are cleared.
6. Properly record wins, ties, or draws in the ranking system.
7. Update the **in-game UI and helper window** in real time.
8. Implement break-shot placement with the **1-ball at the front of the rack**.
9. Fix **Ctrl+D debug overlay** for easier testing.

---

## Status

- Fully verified in **15-ball simulation matches**:
  - Scoring, turns, fouls, combination shots, and win-by-score all behave correctly.
- Still to confirm:
  - 3-ball matches
  - Exact ties
  - Behavior on **real camera-tracked tables** (temporary occlusions are handled by waiting for a short clear interval before ending the match).