# Integration Data Flow: Tracking, Godot, LED (Handover)

**Ticket:** #72 (*[Integration] Understand Communication & Retrieve Game Data from Godot*).

**Purpose:** a single consolidated map of how data moves across the three systems
(camera tracking, the Godot game, the LED/Pi side), what game data the Godot engine
exposes, and how that data is (already) retrieved today. This is a research/handover
document; it points at code that already exists and works, rather than proposing new
features.

**Status:** as-is, verified from source on 2026-07-14. It stitches together the two
existing wire contracts:
- `docs/Tracking-to-Game-Data-Contract.md`: the camera → game half.
- `docs/LED_Message_Contract.md`: the game → LED half.

This document adds the missing middle: what the Godot game exposes internally, and the
two live consumers that already read it.

---

## 1. End-to-end data flow

```
┌──────────────────────┐   UDP    ┌──────────────────┐   MQTT    ┌───────────────────────────┐
│ Tracking (C++)       │ :5005    │ bridge           │ topic     │ Godot game (Game_2.0)     │
│ tracking_publisher   ├─────────►│ udp_to_mqtt.py   ├──────────►│ Gameboard/mqtt.gd         │
│  JSON per frame      │ datagram │  raw passthrough │ "tracking"│  subscribes "tracking"    │
└──────────────────────┘          └──────────────────┘  QoS 0    └────────────┬──────────────┘
   (sim stand-in:                                                              │ parse JSON
    Simulation/DataSender.gd                                                   ▼
    also sends to UDP :5005)                                        ┌───────────────────────┐
                                                                    │ DataReceiver.gd       │
                                                                    │  → balls / pockets    │
                                                                    └──────────┬────────────┘
                                                                               ▼
                                                                    ┌───────────────────────┐
                                                                    │ Observer.gd           │
                                                                    │  movement / turns /   │
                                                                    │  table-clear          │
                                                                    └──────────┬────────────┘
                                                                               ▼
                                                                    ┌───────────────────────┐
                                                                    │ Referee + RuleHandlers│
                                                                    │  scoring / fouls /    │
                                                                    │  win conditions       │
                                                                    └──────────┬────────────┘
                                                                               ▼
                                                                    ┌───────────────────────┐
                                                                    │ SignalBus (autoload)  │  ◄── the game's
                                                                    │  game events + state  │      public event bus
                                                                    └───┬───────────────┬───┘
                                                       reads internally │               │ reads + republishes
                                                                        ▼               ▼
                                                   ┌────────────────────────┐   ┌──────────────────────┐   MQTT    ┌──────────────┐
                                                   │ HelperScreen (HUD)     │   │ LedPublisher.gd      │ "game/    │ LedServer.py │
                                                   │  in-game scoreboard    │   │  JSON semantic events├──────────►│  on the Pi   │
                                                   │  overlay (Consumer A)  │   │  (Consumer B)        │ lights"   │  drives LEDs │
                                                   └────────────────────────┘   └──────────────────────┘  QoS 0    └──────────────┘
```

**Two independent MQTT topics, one broker (`:1883`):**

| Topic | Direction | Producer | Consumer | Payload |
|-------|-----------|----------|----------|---------|
| `tracking` | camera → game | `tracking_publisher.cpp` (via bridge) | `Gameboard/mqtt.gd:14` | JSON frame (balls, pockets, cue) |
| `game/lights` | game → Pi | `LedPublisher.gd` | `LedServer.py:213` | JSON semantic event (see §4) |

The two halves are fully decoupled: the game consumes tracking data, derives game state,
and re-emits *semantic game events* on a separate topic. The LED side never sees tracking
data, only high-level events.

---

## 2. What the Godot game exposes internally

All game state is surfaced through one public event bus, the `SignalBus` autoload
(`src/Game_2.0/signal_bus.gd`), plus two state-holding autoloads that any node can read
directly.

### 2.1 SignalBus signals (the public event surface)

| Signal | Payload | Fired when | Emitter |
|--------|---------|-----------|---------|
| `game_started(players)` | array of Player | a match starts | `Gamemanager.game_start()` |
| `activePlayer_changed(name)` | player name | the turn switches | `Gamemanager.switch_turn()` |
| `display_pottedball(ball)` | dict (color, pocket, creditPlayer) | a pot is adjudicated | `Referee.compare()` |
| `player_color(player, color)` | name, `FULL`/`STRIPED` | a group is assigned | `Gamemanager.set_color()` |
| `player_won(name)` / `player_lost(name)` | player name | game ends | rule handlers |
| `player_draw(score)` | int | Rotation/One-Pocket tie | `RotationRuleHandler` |
| `send_turn_score(score)` / `send_final_score(score)` | int | end of turn / end of game | Referee / handlers |
| `rack_observed(colors)` | array of colors | every camera frame with object balls | `Observer._report_balls_on_table()` |
| `table_cleared()` | (none) | no object balls for the debounce | `Observer._check_table_cleared()` |
| `rule_message(message)` | string (e.g. `FOUL:...`) | a rule event/foul | Referee / handlers |
| `player_eliminated(name)` | name | Cutthroat only | `CutthroatRuleHandler` |
| `cutthroat_balls_updated(...)` | array | Cutthroat only | `CutthroatRuleHandler` |
| `one_pocket_state_updated(scores, target_pockets)` | arrays | One-Pocket only | `OnePocketRuleHandler` |

### 2.2 Directly-readable state (autoloads)

| Where | Field | Meaning |
|-------|-------|---------|
| `Gamemanager` (`Gamemanager/Gamemanager.gd`) | `active_player` | the `Player` currently on turn |
| | `players` | the turn-rotation queue of `Player` nodes |
| `Player` (`Player/Player.gd`) | `player_name` | display name |
| | `score` | running score (int) |
| | `own_color` | group: `FULL` / `STRIPED` / `NONE` |
| | `is_on_turn`, `is_eliminated` | turn / Cutthroat elimination flags |
| `Observer` (`Gameboard/observer.gd`) | `balls` | per-colour last known position (normalized 0 to 1) |
| | `pocketed_balls` | which colours have been potted |

So the game exposes, at any moment: score, active player, group assignment, per-ball
positions, potted balls, turn count, and full game-over state, either as a live signal or
as a directly-queryable field on an autoload.

---

## 3. Reading a game data field from Godot: two working examples

The acceptance criterion "at least one example of successfully reading a game data field
from Godot" is already satisfied twice by shipping code.

### 3.1 Consumer A: HelperScreen (internal read)
`src/Game_2.0/ui-skeleton/scenes/HelperScreen/helper-screen.gd`

The in-game HUD/scoreboard reads game data live and renders it as an overlay:
- Subscribes to `activePlayer_changed`, `display_pottedball`, `player_color`,
  `player_won`/`player_lost`, `send_turn_score`/`send_final_score` (`_ready()`, lines 47 to 54).
- For Rotation, reads the score directly off the state every frame:
  `Gamemanager.active_player.score` (`_score_for_name()` / `_process()`, lines 73 to 83).

This proves an intra-engine read of the `score` field.

### 3.2 Consumer B: LedPublisher → LedServer (external read, over MQTT)
`src/Game_2.0/LedPublisher/LedPublisher.gd` → `src/Hardware/LedServer.py`

`LedPublisher` subscribes to the same SignalBus events, reads game state
(`Gamemanager.active_player.score`, `.own_color`, `Gamemanager.players`) and republishes
it as JSON on MQTT `game/lights` (`_active_player()`, `on_player_won()`, lines 39 to 102).
`LedServer.py` (`:213`) subscribes to `game/lights` and consumes those fields on the Pi.

This proves a fully external read: a separate process, in a different language, on a
different machine, retrieving Godot's `score` / active-player fields over the network.

---

## 4. What the LED side receives (recap of `game/lights`)

Fully specified in `docs/LED_Message_Contract.md`. Semantic events only; never colours.
Common envelope: `{ "schema": 1, "type": "<event>", ... }`.

| `type` | Key fields | Carries game data |
|--------|-----------|-------------------|
| `turn_changed` | `player.name`, `player.group` | active player |
| `group_assigned` | `player.name`, `player.group` | group assignment |
| `ball_potted` | `player.*`, `ball.color`, `ball.pocket` | pot + who |
| `foul` | `player.*`, `foul` | foul kind |
| `player_won` / `player_lost` | `player.name`, `score` | final score |

---

## 5. Retrievable data across all three systems (summary)

| System | How to read it | Data available |
|--------|----------------|----------------|
| **Tracking (camera)** | subscribe MQTT `tracking` (or UDP :5005) | per-frame ball colours + normalized positions, pocket events, cue markers, `moving` flag (see `Tracking-to-Game-Data-Contract.md`) |
| **Godot (game)** | connect a `SignalBus` signal, or read `Gamemanager`/`Player`/`Observer` fields | score, active player, group, potted balls, per-ball positions, turn count, win/lose/draw, fouls, rule messages |
| **LED / Pi** | subscribe MQTT `game/lights` | semantic events: turn changes, group assignment, pots, fouls, final scores (`LED_Message_Contract.md`) |

---

## 6. Display

**Already delivered (projected overlay):** the `HelperScreen` HUD is an in-game scoreboard
overlay showing names, whose turn it is, live score, potted balls per player, group icons,
elapsed time, turn count, and an end-of-game popup with the winner and final score. No work
is needed for the on-table projected display; it consumes the exposed game data described
in §2 and is the reference example of displaying it.

---

## 7. Acceptance-criteria checklist (#72)

| Criterion | Status | Evidence |
|-----------|--------|----------|
| Map full data flow Tracking → MQTT → Godot → LED | ✅ | §1 (this doc) + the two wire contracts |
| Identify what game data Godot exposes | ✅ | §2: SignalBus signals + Gamemanager/Player/Observer state |
| Document how the LED system receives events / what it expects | ✅ | `LED_Message_Contract.md`, recapped in §4 |
| ≥1 example of reading a game data field from Godot demonstrated | ✅ | §3: HelperScreen (internal) + LedPublisher→LedServer (external) |
| Written summary of retrievable data across all three systems | ✅ | §5 |
| Proposal for how the data could be displayed | ✅ | §6: existing HUD overlay as the delivered display |
