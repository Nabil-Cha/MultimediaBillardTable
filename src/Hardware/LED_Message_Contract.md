# LED Message Contract — `game/lights`

Reference for the messages the **game** publishes for the LED strip. The game
sends **semantic events** (what happened in the match) — never colours or
animations. The Pi is free to map each event to whatever lighting it wants.

---

## Transport

| | |
|---|---|
| **Broker** | MQTT (Mosquitto), `tcp://<broker-host>:1883` |
| **Topic** | `game/lights` |
| **Direction** | Game → Pi (the Pi subscribes) |
| **Payload** | A single JSON **object**, UTF-8 |
| **Retained / QoS** | Not retained, QoS 0 (fire-and-forget, one message per event) |

> **Migration note:** this replaces the old payload, which was a bare RGB array
> like `[0, 255, 0]`. The new payload is always a JSON object with a `type`
> field. There is no backward compatibility — the Pi should expect the object
> form only.

---

## Common envelope

Every message shares the same outer shape:

```json
{ "schema": 1, "type": "<event_type>", "...": "event-specific fields" }
```

| Field | Type | Meaning |
|---|---|---|
| `schema` | integer | Version of this contract. Currently `1`. Lets the Pi detect/ignore formats it doesn't understand. |
| `type` | string | Which event this is (see the catalogue below). Drives everything on the Pi side. |
| *(others)* | — | Depend on `type`. |

**Robustness expectations for the Pi:**
- Ignore any message whose `schema` it doesn't support.
- Ignore any unknown `type` instead of crashing.
- Treat missing optional fields defensively.

---

## Shared sub-objects

### `player`

Who the event is about. Present on most events.

| Field | Type | Meaning |
|---|---|---|
| `name` | string | Display name of the player, e.g. `"Player 1"`. |
| `group` | string enum | The player's assigned ball group: `FULL`, `STRIPED`, or `NONE` (before groups are decided). |

> On `player_won` / `player_lost`, `player` only carries `name` (no `group`).

---

## Enumerations

### `group`
| Value | Meaning |
|---|---|
| `FULL` | Plays the solid balls (1–7). |
| `STRIPED` | Plays the striped balls (9–15). |
| `NONE` | No group assigned yet (open table, start of game). |

### `foul`
The kind of foul, sent **without** the internal `FOUL:` prefix.

| Value | Meaning |
|---|---|
| `CUE_BALL_POCKETED` | The white (cue) ball was potted. |
| `BALL_OFF_TABLE` | A ball left the playing surface. |
| `WRONG_BALL_FIRST` | First ball hit was not from the player's group. |
| `WRONG_BALL_TOUCHED` | A ball that shouldn't be touched was touched. |
| `BLACK_TOO_EARLY` | The black (8) ball was potted before clearing the group. |

---

## Event catalogue

### 1. `turn_changed`

**When:** the active player changes (a new turn begins).
**Implies:** "it is now this player's turn." Good for showing whose turn it is, e.g. lighting the strip in that player's group colour.

```json
{ "schema": 1, "type": "turn_changed",
  "player": { "name": "Player 1", "group": "STRIPED" } }
```

| Field | Meaning |
|---|---|
| `player.name` | The player now on turn. |
| `player.group` | Their group (`FULL` / `STRIPED` / `NONE` if not yet assigned). |

---

### 2. `group_assigned`

**When:** a player is assigned their ball group (solids vs stripes) for the first time, after the table opens.
**Implies:** "from now on this player is FULL/STRIPED." Useful to lock in each side's colour.

```json
{ "schema": 1, "type": "group_assigned",
  "player": { "name": "Player 1", "group": "STRIPED" } }
```

| Field | Meaning |
|---|---|
| `player.name` | The player who just got a group. |
| `player.group` | The group assigned (`FULL` or `STRIPED`). |

---

### 3. `ball_potted`

**When:** a ball drops into a pocket (one message per potted ball).
**Implies:** a successful pot. The Pi can react generally, or vary the effect by which ball / whose group.

```json
{ "schema": 1, "type": "ball_potted",
  "player": { "name": "Player 1", "group": "STRIPED" },
  "ball":   { "color": "YELLOW_STRIPE", "pocket": 2 } }
```

| Field | Meaning |
|---|---|
| `player.name` | The player who was on turn when the ball dropped. |
| `player.group` | That player's group. |
| `ball.color` | The potted ball's identity, e.g. `YELLOW_STRIPE`, `RED`, `BLACK`, `WHITE`. |
| `ball.pocket` | Index of the pocket it fell into (`0`–`5`). |

> `ball.color` follows the game's naming: solids are the plain colour
> (`YELLOW`, `RED`, …), stripes carry the `_STRIPE` suffix
> (`YELLOW_STRIPE`, …), plus `BLACK` (8) and `WHITE` (cue).

---

### 4. `foul`

**When:** the active player commits a foul.
**Implies:** something went wrong on that turn. The Pi can show a generic "foul" effect or vary it by the foul kind.

```json
{ "schema": 1, "type": "foul",
  "player": { "name": "Player 1", "group": "STRIPED" },
  "foul": "CUE_BALL_POCKETED" }
```

| Field | Meaning |
|---|---|
| `player.name` | The player who committed the foul. |
| `player.group` | That player's group. |
| `foul` | One of the `foul` enum values above. |

---

### 5. `player_won`

**When:** a player wins the game (e.g. legally pots the black after clearing their group).
**Implies:** end of game, this player won.

```json
{ "schema": 1, "type": "player_won",
  "player": { "name": "Player 1" }, "score": 42 }
```

| Field | Meaning |
|---|---|
| `player.name` | The winner. |
| `score` | The winner's final score (integer). |

---

### 6. `player_lost`

**When:** a player loses the game (e.g. pots the black too early).
**Implies:** end of game, this player lost.

```json
{ "schema": 1, "type": "player_lost",
  "player": { "name": "Player 1" }, "score": 0 }
```

| Field | Meaning |
|---|---|
| `player.name` | The player who lost. |
| `score` | Their final score (integer). |

> A game typically ends with **one** of `player_won` / `player_lost`, depending
> on how it was decided. Treat both as "game over" signals.

---

## Quick reference

| `type` | Fires when | Key fields |
|---|---|---|
| `turn_changed` | A new player's turn starts | `player.name`, `player.group` |
| `group_assigned` | A player gets FULL/STRIPED | `player.name`, `player.group` |
| `ball_potted` | A ball is pocketed | `player.*`, `ball.color`, `ball.pocket` |
| `foul` | A foul is committed | `player.*`, `foul` |
| `player_won` | A player wins | `player.name`, `score` |
| `player_lost` | A player loses | `player.name`, `score` |

---

## Notes & guarantees

- **No colours, ever.** The game never sends RGB. All colour/animation choices
  are the Pi's responsibility.
- **One event = one message.** Events are not batched.
- **Order is best-effort** over QoS 0; design the Pi to react per-message rather
  than assuming a strict sequence.
- **Forward compatibility:** if `schema` is bumped, new/optional fields may be
  added. Ignore unknown fields and unknown `type`s.
