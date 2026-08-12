# Cutthroat

Cutthroat is the three-player billiard game mode in `src/Game_2.0`. This
document is the reference for how the mode is supposed to behave — please diff
changes to the Cutthroat files against it before merging.

## What the mode is

Cutthroat is a survival game for **exactly 3 players**. Each player owns a
fixed group of five balls, assigned by the order the players were selected:

| Player | Balls | Group |
|---|---|---|
| Player 1 | 1–5 | low |
| Player 2 | 6–10 | mid |
| Player 3 | 11–15 | high |

The **8-ball is an ordinary ball** here (it is simply ball 8 in Player 2's
group) — there is no special loss rule for it.

You try to pocket your **opponents'** balls. A player whose five balls are all
off the table is **eliminated** and skipped in the turn rotation. The last
player who still has at least one of their own balls on the table **wins
immediately**.

## How a turn works

- A shot that pockets **any** ball — including one of your own — keeps your
  inning going. Pocketing your own ball is legal, but the ball stays down, so
  it only hurts you.
- There is **no first-contact restriction**: you may drive the cue ball into
  any object ball first.
- A shot that pockets nothing ends your turn.
- **Fouls** (turn ends immediately, no other penalty):
  - pocketing the cue ball (scratch);
  - a ball leaving the table;
  - an object ball moving before the cue ball.
- **Self-elimination:** if you pocket your own last ball, your turn ends even
  though a ball dropped, and you are out.

## No spotting (digital limitation — deliberate)

In real-world Cutthroat a foul lets each opponent bring one of their pocketed
balls back onto the table, which can even revive an eliminated player. This is
**intentionally not implemented**: neither the camera tracking nor the game
pipeline supports a ball returning to play (there is no "un-pocket" event, and
the rules state only moves one way). Therefore:

- pocketed balls stay pocketed, whatever happens afterwards;
- **elimination is permanent**;
- fouls only end the turn.

## How the match ends

The moment only one player still has a ball of their own on the table, that
player wins. The win popup is shown on the Cutthroat in-game screen and the
result is recorded in the Cutthroat ranking as a **win count** (this mode has
no point score; the score sentinel is `-1`, like Nine-Ball and Rotation).

There is no draw in Cutthroat.

## Implementation map

- `src/Game_2.0/Rulesets/CutthroatRuleset.gd` — turn flags. The dictionary
  insertion order is the foul precedence in `Referee.compare()` (first
  mismatched flag ends the turn): `white_pocketed`, `ball_off_table`,
  `self_eliminated`, `pocketed`. Deliberately **no `white_first`** (same
  removal as One Pocket): first-moved detection false-fires on re-racks /
  scenario teleports, and Cutthroat has no first-contact rule anyway.
- `src/Game_2.0/Referee/RuleHandlers/CutthroatRuleHandler.gd` — group
  ownership, elimination, win. Group counts are derived from
  `referee.remaining_balls_numbers` (never from Observer counters), so
  duplicate pocket events cannot double-count.
- `Referee.gd` — `"Cutthroat"` arms in `select_ruleset` / `calculate_score`,
  plus a `has_method`-guarded `on_game_started` roster hook.
- `Player.is_eliminated` + `Gamemanager.switch_turn` skip loop — eliminated
  players stay in the queue but never take a turn. The flag is only ever set
  by the Cutthroat handler and is reset in `game_start`, so the other modes
  are unaffected.
- `ui-skeleton/player-selection.*` — a third name slot appears **only** when
  the selected ruleset is Cutthroat; every other mode keeps the exact
  two-player screen and flow.
- `ui-skeleton/scenes/HelperScreen/helper-screen-cutthroat.*` — dedicated
  3-column HUD (name, balls-remaining count, ELIMINATED tag, tray of pocketed
  balls shown under their **owner**, and a static group label under the tray:
  `1-5` / `6-10` / `11-15`, matching the fixed join-order groups). Routed from
  `one-pocket-setup.gd`.
- `SignalBus`: `player_eliminated(player)`, `cutthroat_balls_updated(Array)`
  — emitted only by the Cutthroat handler, inert in other modes.

## Testing in the simulation

Scenario keys in the simulation window (`src/Simulation/scenes/main.gd`) —
select Cutthroat, enter 3 players, start, and take a soft shot first so a turn
is in progress:

- **9** — `cutthroat_scratch_foul`: ball 6 drops *and* the cue ball scratches;
  the turn must switch with the scratch foul message (not count as a clean
  continue), P2 shows Balls: 4.
- `cutthroat_self_elimination` is defined in the Simulation's `SCENARIOS`
  dictionary, but the final branch does not bind it to a key: **0** now calls
  `end_match()`. Bind a free key or invoke `load_scenario()` from code before
  testing that preset.
- **-** (minus) — `cutthroat_p3_wins`: balls 1–10 drop; P1 then P2 are
  eliminated and P3 wins immediately; +1 win appears in the Cutthroat ranking.

## Known limitations / pre-existing issues (not addressed by this mode)

- The **table LED** alternates red/blue per turn without meaning a specific
  player — with three players the colors carry no identity (pre-existing
  two-color toggle in `Gamemanager.display_color_on_table`).
- ~~`Gamemanager.players` accumulates across "Back to menu" restarts~~ —
  **fixed 2026-07-02** (during One Pocket testing): player-selection now calls
  `Gamemanager.clear_players()` before re-adding the picked names, and two
  identical player names are refused at match start. See
  `docs/GameMode/one-pocket.md`.
- `game_start` resets scores **after** popping the first shooter, so the first
  shooter's score survives from a previous match (pre-existing; harmless for
  Cutthroat, which does not use `Player.score`).
- A ball knocked **off the table** stays in the rack model until tracking sees
  it again, so its group cannot be emptied until it is physically replaced.
- Two players with the **same name** break the name-based HUD matching
  (pre-existing in all HUDs).
- The real camera's pocket-event **color vocabulary** is normalized game-side
  (`DataReceiver.normalize_pocket_color`). Pocket numbering is now canonical
  across the camera configuration, Simulation, and game; it still needs a
  physical-table verification — see `docs/Tracking-to-Game-Data-Contract.md`.
- `ui-skeleton/cutthroat-setup.tscn` is an **unused orphan** scene (no script,
  not referenced by any flow); the Cutthroat flow uses the shared
  `one-pocket-setup.tscn` like every other mode.
- `RankingManager.add_entry` **silently drops** entries for a mode missing
  from `user://ranking.json` (pre-existing). The shipped default has had the
  `"Cutthroat"` key from the start, so this only bites a hand-edited or
  very old user file — if a win doesn't appear in the ranking, delete
  `user://ranking.json` and restart (it is re-seeded from the default).

## Status

- Implemented 2026-07-02; **not yet runtime-verified** (this project's Godot
  runs are done manually).
- To verify in the simulation: the three scenario keys above; free play with a
  full 15-ball rack (own-ball pocket keeps the inning, no-pocket switches the
  turn, eliminated players are skipped); and a regression pass — one full
  Eight-Ball, Nine-Ball, and Rotation match must behave exactly as before.
- Still to confirm afterwards: behaviour on the **real camera table** (blocked
  on the pre-existing pocket-event vocabulary mismatch above).
