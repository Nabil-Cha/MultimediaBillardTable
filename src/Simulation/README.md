# Simulation and Game-Logic Handover

The Simulation is a Godot development tool that replaces the physical billiard
table and camera tracker. It sends ball positions and pocket events in the same
JSON format as the live tracker, so `Game_2.0` can exercise its normal receiver,
observer, referee, scoring, turn, and end-of-game paths without the hardware.

This README describes the combined state of the `Simulation_Team` branch at
commit `5e14b18e`. The summary includes the whole branch integration, not only
changes by one contributor.

## Data flow

```text
Simulation -> UDP :5005 -> SimulationAssistant -> MQTT "tracking" -> Game_2.0
           \-----------------------------------------------------> Game_2.0
                                direct MQTT
```

The Simulation sends:

- normalized positions for every ball still on the table;
- base color and ball type in the same vocabulary as the camera tracker;
- pocket events containing `ballColor` and a pocket id from `0` to `5`.

Pocket numbering is canonical across the Simulation, camera configuration, and
game logic:

| Id | Pocket |
|---:|---|
| `0` | top-right |
| `1` | top-middle |
| `2` | top-left |
| `3` | bottom-right |
| `4` | bottom-middle |
| `5` | bottom-left |

See [Tracking-to-Game-Data-Contract](../../docs/Tracking-to-Game-Data-Contract.md)
and [Integration-Data-Flow](../../docs/Integration-Data-Flow.md) for the complete
tracking, game, MQTT, and LED contracts.

## Starting the Simulation

### Recommended: UDP with SimulationAssistant

UDP is the current default and supports the configured 60 Hz send rate.

1. Follow the [SimulationAssistant instructions](../SimulationAssistant/README.md)
   and start the assistant.
2. In `scenes/DataSender.gd`, keep:

   ```gdscript
   var use_udp := true
   ```

3. Start `Game_2.0`, then run this Godot project.

The Simulation sends UDP to `127.0.0.1:5005`. The assistant forwards the data
to the MQTT `tracking` topic consumed by the game.

### Direct MQTT without SimulationAssistant

1. Start a local MQTT broker, for example [Mosquitto](https://mosquitto.org/),
   on port `1883`.
2. In `scenes/DataSender.gd`, set:

   ```gdscript
   var use_udp := false
   ```

3. Start `Game_2.0`, then run this Godot project.

The Godot MQTT add-on currently limits this path to about 6 frames per second;
see the [MQTT add-on notes](addons/mqtt/README.md). On Windows, the Mosquitto
installation directory may need to be added to `PATH`.

## Controls

| Input | Action |
|---|---|
| Aim with mouse | Rotate the cue around the cue ball |
| Hold/release left mouse | Charge and take a shot |
| `R` | Restart the current rack and re-enable shooting |
| `C` | Toggle Creative Mode |
| Drag / arrow keys | Move the selected ball in Creative Mode |
| `1` | Load the standard Eight-Ball rack |
| `2` | Load the standard Nine-Ball rack |
| `3` | Load the three-ball rack |
| `0` | End the simulated match and disable shooting |

In Eight-Ball mode, physically pocketing the black ball also ends the
simulation and disables further cue input. Press `R` to start again.

## Automated rule scenarios

Start `Game_2.0`, select the matching game mode and players, start the match,
and then press the scenario key in the Simulation window. Scenarios wait one
second before sending generated pocket events. Multi-event scenarios space
events by `0.2` seconds so the game processes them in separate frames.

| Key | Scenario | Expected game behavior |
|---|---|---|
| `4` | Eight-Ball cue-ball scratch | `WHITE` pocket event; foul, turn switch, and physical ball-in-hand flow |
| `5` | Eight-Ball wrong first hit | A stripe is placed before the shooter's solid; tests the first-ball foul through an actual shot |
| `6` | Eight-Ball black pocketed early | `BLACK` is sent while group balls remain; shooter loses |
| `7` | Eight-Ball legal own-ball pocket | Places a legal solid-ball shot for manual execution |
| `8` | Eight-Ball legal win | Sends solids 1-7 followed by the black; active player wins |
| `9` | Cutthroat scratch plus opponent ball | Opponent ball drops and cue ball scratches; the scratch takes foul precedence |
| `-` | Cutthroat Player 3 win | Sends balls 1-10; Players 1 and 2 are eliminated and Player 3 wins |

`cutthroat_self_elimination` is also defined in the `SCENARIOS` dictionary,
but the final branch has no key bound to it: `0` is assigned to `end_match()`.
Call `load_scenario("cutthroat_self_elimination")` from code or bind a free key
before using that preset. This differs from the older Cutthroat document, which
still lists `0` as the scenario key.

### Adding a scenario

Add an entry to `SCENARIOS` in `scenes/main.gd`:

```gdscript
"my_scenario": {
    "balls": [1, 2, 8],
    "positions": [Vector2(600, 340), Vector2(700, 340), Vector2(800, 340)],
    "cue_pos": Vector2(310, 340),
    "pocket_event_delay": 1.0,
    "pocket_event_interval": 0.2,
    "pocket_events": [
        {"hole": 3, "color": 16}
    ]
}
```

Then bind a free key in `_unhandled_input()` and call
`load_scenario("my_scenario")`. Ball numbers `1-7` are solids, `8` is black,
`9-15` are stripes, and `16` is the cue ball. The usable table area is roughly
`Vector2(90, 90)` to `Vector2(1110, 600)`.

## Combined Simulation-Team changes

The branch changed both the simulator and the real game path. The important
final behaviors are collected here so a handover does not have to reconstruct
them from individual commit messages.

### Simulator and tracking compatibility

- Position frames now mirror the camera's separate color/type fields, while
  pocket-event colors use the game's solid/stripe vocabulary.
- Pocket ids are passed through unchanged. Pocket detection now chooses the
  nearest canonical pocket center within a snap radius, fixing edge entries
  that could previously be reported as the neighboring middle pocket.
- Automated Eight-Ball and Cutthroat pocket-event sequences exercise the same
  UDP/MQTT receiver path as live tracking.
- The black ball ends an Eight-Ball simulation and locks cue input until reset.
- The game consumes the current camera cue schema and renders the live aiming
  line in the correct direction.

### Shared game-state, foul, and reset logic

- Pocket events received before a match starts are blocked. The preparation
  screen also requires a three-second quiet period before the start button is
  enabled, preventing delayed setup events from contaminating a new match.
- Returning to player selection clears the previous roster and stale match
  state. In-game helper screens provide a Reset Data Flow action.
- Referee evaluation checks all rule mismatches and gives real fouls priority
  over an ordinary end-of-turn condition. Fouls use their own transition path
  and publish structured foul state.
- Eight-Ball and Nine-Ball fouls can pause normal shot detection while the
  incoming player physically places the cue ball and confirms ball-in-hand.
- Unknown pocket colors are quarantined, duplicate object-ball events do not
  score twice, brief table-clear occlusion is guarded, and out-of-bounds
  detection is debounced.
- The game-end/debug overlay shows rule results for four seconds and supports a
  live `Ctrl+D` debug view.
- Game-to-LED events and the complete tracking-to-game-to-LED flow are
  documented in `docs/Integration-Data-Flow.md`.

### Eight-Ball

- Group assignment, own-ball continuation, scratches, wrong-first-ball fouls,
  early-black loss, and legal-black win are handled by the Referee.
- The legal 8-ball gate checks the distinct balls remaining in the rack model,
  rather than event counters, so duplicate events do not create false wins.
- A scratch on the stroke that pockets the 8 is a loss.

See [Eight-Ball adjudication](../../docs/GameMode/eight-ball.md).

### Nine-Ball

- A legal 9-ball pocket resolves the rack once and records the winner; the UI
  no longer creates wins independently.
- A short decision grace period catches a same-shot scratch, and a late
  pocket-only frame can still resolve the correct shooter's rack.
- A scratch while pocketing the 9 is a terminal loss because this system cannot
  respot balls. Lowest-ball-first remains a foul rule, but unreliable physical
  first-contact detection is not used as an additional win gate.
- Per-match flags and rack state are reset so results cannot leak into the next
  game, and 9-ball pocket scoring is awarded once.

See [Nine-Ball win and reset logic](../../docs/GameMode/nine-ball-win-and-game-reset.md).

### Rotation

- The rack is detected from the balls on the table and supports 3-15 balls.
- Points equal the pocketed ball numbers. They remain provisional until the
  complete stroke is known and are discarded when that stroke is illegal.
- A player wins as soon as they reach the rack's guaranteed majority threshold
  (61 of 120 for a full rack). If the table clears first, the higher score wins;
  a tie gives the bonus/winning point to the last legal scorer. Only the
  degenerate no-legal-scorer tie remains a draw.
- Win registration is guarded so late or duplicate events cannot add multiple
  ranking entries.

### Cutthroat

- The mode supports exactly three players with groups `1-5`, `6-10`, and
  `11-15`; the 8-ball is an ordinary member of the second group.
- Players are eliminated when their group is gone, eliminated players are
  skipped, and the last surviving player wins. A self-eliminating shooter loses
  the inning even when balls were pocketed.
- Scratches and out-of-bounds events end the turn. Balls are never respotted.

See [Cutthroat rules and implementation](../../docs/GameMode/cutthroat.md).

### One Pocket

- The breaker chooses one of the two foot-rail corner pockets before the match;
  the opponent receives the other.
- A ball in the shooter's pocket scores and continues the inning; a ball in the
  opponent's pocket scores for that opponent and ends the inning; neutral balls
  remain dead because the tracking system cannot represent respotting.
- Scratches and out-of-bounds fouls deduct one point. Scores can become
  negative. Three consecutive fouls lose the rack.
- Eight points wins immediately. If the table clears first, the higher score
  wins and equal scores draw.

See [One Pocket rules and implementation](../../docs/GameMode/one-pocket.md).

## Branch audit coverage

This documentation was checked against the final files and all game/simulation
work on the branch after the earlier `Simulation_Team` integration point
`344c2d7d`. That includes the functional commits `b775825d`, `1dc4d615`,
`c3e595f0`, `431ace00`, `bd0cc2f9`, `5bf01af8`, `bbe37d35`, `f48c463d`,
`9b4b138b`, `1eecbddf`, `c78e400c`, `e590c11a`, `eea8c8d7`, and `5e14b18e`,
plus the translation and integration-documentation commits `6f1e601f` and
`85646913`. Merge-only and unrelated uploaded-file commits do not add another
user-facing game behavior to document.

## Remaining verification

- Verify the canonical pocket ids on the physical table, especially pockets
  `0` and `3`, before relying on One Pocket scoring. The nearest-center change
  is simulation-tested but still needs real-camera confirmation.
- Exercise the reduced 3-ball Rotation rack and its tie-break path.
- Verify One Pocket's eight-point win, table-clear draw, and three-foul loss in
  a complete runtime test.
- Bind a key before trying the Cutthroat self-elimination preset.

## Troubleshooting

- UDP mode requires port `5005`; direct MQTT requires port `1883`.
- Start the game and finish player/mode setup before firing a scenario.
- If no data reaches the game, confirm `use_udp` matches the selected transport
  and that SimulationAssistant or Mosquitto is running.
- The console logs scenario names, emitted pocket colors/ids, and `[RULEDBG]`
  rule decisions. Press `Ctrl+D` in `Game_2.0` for the live debug overlay.
