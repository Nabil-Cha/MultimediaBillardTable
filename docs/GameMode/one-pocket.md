# One Pocket

One Pocket is the two-player, pocket-ownership billiard game mode in
`src/Game_2.0`. This document is the reference for how the mode is supposed to
behave — please diff changes to the One Pocket files against it before merging.

## What the mode is

One Pocket is a race to **8 points** between **exactly 2 players**. Each
player owns one **corner pocket on the foot rail** (the rack end); the four
remaining pockets are neutral. Every object ball is worth one point — the
**8-ball is an ordinary ball** here.

| Player | Pocket | Canonical pocket id |
|---|---|---|
| Player 1 | top-right | 0 |
| Player 2 | bottom-right | 3 |

Pocket ownership is fixed by the order the players were selected and is shown
on the One Pocket in-game screen. The pocket ids use the **canonical
numbering** shared by the camera and the simulation physics
(`0`=top-right, `1`=top-middle, `2`=top-left, `3`=bottom-right,
`4`=bottom-middle, `5`=bottom-left — see
`docs/Tracking-to-Game-Data-Contract.md`). If the real table's rack end turns
out to be the camera's left, only `OnePocketRuleHandler.TARGET_POCKETS` needs
flipping to `[2, 5]`.

## How a turn works

- A ball into **your own pocket**: +1 point for you, **your inning
  continues**.
- A ball into the **opponent's pocket**: +1 point for the opponent (classic
  rule — whoever's pocket it is gets the point), and your turn ends.
- A ball into a **neutral pocket** is **dead**: it stays off the table,
  scores for nobody, and your turn ends.
- A shot that pockets nothing ends your turn.
- There is **no first-contact restriction**: you may drive the cue ball into
  any object ball first.
- **Fouls** (turn ends **and the shooter loses one point; scores may become
  negative**):
  - pocketing the cue ball (scratch) — a scratch never scores, whichever
    pocket the cue ball fell into;
  - a ball leaving the table.
- An object ball moving before the cue ball is **not a foul in this mode**
  (deliberate, 2026-07-02 log audit): the Observer's first-moved detection
  fires on every re-rack/scenario teleport, so the `white_first` flag produced
  phantom `WRONG_BALL_FIRST` fouls that stole turns and — because it preceded
  `white_pocketed` in the flag order — masked the scratch penalty. One Pocket
  has no first-contact rule, so the flag carried no rule value here.
- Fouls are tracked per player. A second consecutive foul produces a warning;
  a **third consecutive foul loses the rack**. A legal stroke resets that
  player's consecutive-foul count.

## No spotting (digital limitation — deliberate)

In real-world One Pocket, balls pocketed in a neutral pocket and penalty
("owed") balls are spotted back onto the table. This is **intentionally not
implemented**: neither the camera tracking nor the game pipeline supports a
ball returning to play (there is no "un-pocket" event, and the rules state
only moves one way — same limitation as Cutthroat). Therefore:

- neutral-pocket balls are dead, not spotted;
- the foul penalty is a point deduction instead of an owed ball;
- because balls can die in neutral pockets, 8 points may become unreachable —
  see the table-cleared endgame below.

## How the match ends

- The first player to reach **8 points wins immediately** (this can happen on
  the opponent's shot — the pocket owner gets the point either way).
- If the table is cleared before anyone reaches 8 (reported by tracking via
  `SignalBus.table_cleared`, with the rack-model-empty check as a fallback),
  the **higher score wins**; an exact tie is a **draw**
  (`SignalBus.player_draw`, draw popup on the One Pocket screen).
- The result is recorded in the One Pocket ranking as a **win count** (the
  score sentinel is `-1`, like Nine-Ball, Rotation, and Cutthroat).

Before the match, Player 1 (the breaker) chooses one of the two foot-rail
corner pockets in the setup screen. Player 2 receives the other pocket.

## Implementation map

- `src/Game_2.0/Rulesets/OnePocketRuleset.gd` — turn flags. The dictionary
  insertion order is the foul precedence in `Referee.compare()` (first
  mismatched flag ends the turn): `white_pocketed`, `ball_off_table`,
  `own_pocket_scored`. Deliberately **no `white_first`** (see fouls above).
- `src/Game_2.0/Referee/RuleHandlers/OnePocketRuleHandler.gd` — live pocket
  ownership (`target_pockets`, defaulted from `TARGET_POCKETS`), scoring,
  consecutive-foul tracking, and win/draw. Scores are **handler-local**
  (not `Player.score`, which `game_start` resets too late for the first
  shooter — pre-existing bug, see cutthroat.md) and duplicate pocket events
  cannot double-score (a ball only counts while it is still in
  `referee.remaining_balls_numbers`). The **foul penalty is applied in
  `describe_turn_result`** — `Referee.compare()` calls it exactly once per
  turn end, which makes it the one per-turn hook a handler gets without
  modifying the shared `compare()` path (deliberate trade-off).
- `Referee.gd` — `"OnePocket"` arms in `select_ruleset` / `calculate_score`;
  `_on_table_cleared` now dispatches through the `has_method` guard (was
  hardcoded to Rotation — behavior-identical for Rotation, newly reaches the
  One Pocket handler, still inert for every other mode).
- `SignalBus.one_pocket_state_updated(scores, target_pockets)` — handler
  snapshot for the HUD, indexed by player join order; inert in other modes.
- `ui-skeleton/scenes/HelperScreen/helper-screen-one-pocket.*` — dedicated
  HUD: two player columns (name, pocket badge, "Score: X / 8", tray of balls
  scored in that player's pocket) plus a middle "Neutral (dead)" tray. Trays
  are routed by the pocket-event's pocket id. Handles the win popup **and**
  the draw popup (`player_draw`). Routed from `one-pocket-setup.gd`.
- `src/Simulation/scenes/DataSender.gd` — `POCKET_NAME_MAP` debug labels
  fixed to the canonical numbering (they were mirrored left/right against
  what `get_potted_hole` actually emits, which is where the data-contract
  doc's "mirrored numbering" claim came from).

## Testing in the simulation

This mode has **no scenario hotkeys** (they existed briefly during development
and were removed on request, 2026-07-02) — verification is manual free play.
The sim's **creative mode** (press **C** in the simulation window, then drag
balls with the mouse) makes it fast to line balls up in front of a specific
pocket. Note that a ball that already left the rack model earlier in the match
never scores again if re-reported (the console prints
`duplicate/unknown pocket event ignored`).

Checklist:

- ball into the shooter's **own pocket**: +1, "scored (n/8) - inning
  continues" message, same player keeps shooting;
- ball into the **opponent's pocket**: their point, turn switches;
- ball into a **neutral pocket**: dead-ball tray, nobody scores, turn
  switches;
- **scratch**: `FOUL:CUE_BALL_POCKETED`, shooter −1 (scores may go negative), turn
  switches;
- **three-foul loss**: commit three consecutive scratches/off-table fouls with
  one player → loss popup and the opponent is registered as winner;
- **win**: 8 balls into one player's pocket → win popup, +1 win in the One
  Pocket ranking;
- **draw**: table cleared with equal scores → draw popup (hard to reach
  manually — needs an exact tie; easiest with a reduced rack, e.g. 2 balls
  left, one into each target pocket).

## Known limitations / pre-existing issues (not addressed by this mode)

- The camera's **pocket numbering must be verified once on the real table**:
  drop a ball into the physical top-right pocket and check the console prints
  `pocket=0`. If it does not, flip `OnePocketRuleHandler.TARGET_POCKETS` to
  `[2, 5]` and correct the contract doc — no logic change needed.
- A pocket event **without a usable pocket id** degrades to a dead ball
  (nobody scores) rather than guessing an owner.
- The **table LED** alternates red/blue per turn without meaning a specific
  player (pre-existing two-color toggle); it also flashes the foul color on
  every turn-switch message (pre-existing `LedPublisher.on_foul` behavior).
- `Gamemanager.players` used to **accumulate across "Back to menu" restarts**
  (affected every mode; in the 2026-07-02 One Pocket logs the new match scored
  into the STALE players' slots and names showed as `@Node@...`). **Fixed
  2026-07-02**: player-selection calls `Gamemanager.clear_players()` before
  re-adding the picked names, and starting a match with **two identical
  names is now refused** (name-keyed HUD/ranking cannot tell them apart).
  One Pocket's messages/ranking additionally use `player_name`, which
  survives any node rename.
- Two players with the **same name** break the name-based HUD matching
  (pre-existing in all HUDs).
- `RankingManager.add_entry` silently drops entries for a mode missing from
  `user://ranking.json` (pre-existing). The shipped default has had the
  `"OnePocket"` key from the start; if a win doesn't appear, delete
  `user://ranking.json` and restart (it is re-seeded from the default).

## Status

- Implemented 2026-07-02. **Free play sim-verified the same day** (scoring,
  attribution, inning-keeping, opponent credit, dead balls, scratch penalty,
  clean roster after Back-to-menu).
- Still open: the **win popup** (8 balls into one pocket) and **draw popup**
  (tie at table clear) have not been seen live — verify manually per the
  checklist above; and a regression pass — one full Eight-Ball, Nine-Ball,
  Rotation, and Cutthroat match must behave exactly as before (shared-path
  changes: the `has_method` guard in `Referee._on_table_cleared`, and
  `Gamemanager.clear_players()` at match start).
- Still to confirm afterwards: the real-table pocket-numbering check above.
