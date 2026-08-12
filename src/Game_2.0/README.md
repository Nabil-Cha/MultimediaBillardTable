# Game Documentation

The procject was created using [Godot](https://godotengine.org) and GDScript.

It handles the game logic for various pool game modes. 
The system receives real-time tracking data, projects the ball positions on the table, and enforces game rules accordingly.


## Getting Started with Godot
If you're new to Godot or GDScript, the following tutorials provide an introduction:

- [The ultimate introduction to Godot 4 - Clear Code (11 Hours)](https://www.youtube.com/watch?v=nAh_Kx5Zh5Q)
- [Introduction to Godot](https://docs.godotengine.org/en/stable/getting_started/introduction/introduction_to_godot.html)
- [Learn GDScript in Y Minutest](https://learnxinyminutes.com/gdscript/)


## Project State
The Game supports the following features:

- Receives **tracking data** via **MQTT** and [Protocol Buffers](../tracking_processing.proto)
   - Ball positions and pocket events are processed
   - A 2D model is projected for each ball on the screen
- Multiple Game Modes can be selected in the menu
  - Each mode includes a tutorial (except Rotation) and a ranking screen.
- The game modes **Rotation**, **8 Ball** and **9 Ball** are fully implemented
- The 8 Ball mode includes an **in-game helper screen** to display relevant information
- Player name selection and creation
- Built-in [ranking system](./Rankings/README.md)

## How to Use 
1. **Start the game** using the godot engine
2. **Select a game mode and choose players**
   - **Important**: Players must be selected **before** receiving tracking data
   - Reason: The system automatically switches turns when a ball moves, which requires player data to be set
3. **Start a the tracking software** or use the [simulation](../Simulation/README.md)
   - Make sure a MQTT broker is running

## How to Add a New Game Mode
1. **Create your ruleset file**
   Create `YourModeRuleset.gd` extending `BaseRuleset` in the **Rulesets** Folder:

   ```gdscript
   extends BaseRuleset
   class_name YourModeRuleset
   ```

2. **Define flags in `_ready()` and `clear()`**

   * In `_ready()` set `ruleset = { ... }` with the ideal flag values for a legal turn.
   * In `clear()` reset the same keys to their turn-start defaults (usually `false`).
   * You can copy flags from other modes or add your own.

3. **Observer: integrate flag updates in `processData()` or related handlers**

   Most event detection happens inside `observer.gd`’s `processData()` method. If your new flag depends on ball movement, collisions, or pocketing:

   * Add logic to detect it directly in `processData()` (or `_on_data_receiver_pockets_received` if pocket-related).
   * When detected, emit a signal named for your condition.

   Example for a new `exampleSignal` based on movement:

   ```gdscript
   signal exampleSignal

   func processData() -> void:
       if some_condition_for_example_flag:
           exampleSignal.emit()
   ```

   Or if pocket-related:

   ```gdscript
   func _on_data_receiver_pockets_received(pockets: Array) -> void:
       for p in pockets:
           if some_condition_for_example_flag(p):
               exampleSignal.emit()
   ```

4. **Referee: connect signals and update flags**

   * Connect the new observer signal to a handler in `Referee.gd`:

   ```gdscript
   func _on_observer_exampleSignal() -> void:
       update_flag("example_flag", true)
   ```

5. **Register your mode in `Referee.select_ruleset(name)`**

   ```gdscript
   match name:
       "YourMode":
           ideal_ruleset = YourModeRuleset.new()
           ideal_ruleset.name = "IdealRuleset"
           actual_rulset = YourModeRuleset.new()
           actual_rulset.name = "ActualRuleset"
   ```

6. **Add the mode to the Carousel Menu**  
   - Add it as a Node in the **CarouselMenu** scene, one in *Placeholders* and one in *Items*.  
   - Add a Label to the one in *Items* and name it after your game mode.  
   - In `CarouselMenu.gd`, find the function `_on_button_select_pressed()` and add:  

   ```gdscript
   elif current_item.get_node("YourNewLabel"):
       get_tree().get_first_node_in_group("Referee").select_ruleset("GamemodeName")
   ```

   - In `_on_button_tutorial_pressed()`, you can add a tutorial for your new game mode.  
   - If you have a ranking scene for your mode, implement it similarly to the tutorial function `in _on_button_ranking_pressed()` for switching scenes.  

## Pocket Event Color Mapping

The Simulation sends pocket events to Game_2.0 via the path `Simulation → bridge → MQTT → Game_2.0`. The color strings sent by the Simulation match the color strings expected by `Referee.gd`. This mapping has been verified end-to-end.

### Verified mapping

| Ball type | Simulation sends | Game_2.0 receives | Status |
|-----------|------------------|-------------------|--------|
| Cue ball | `WHITE` | `WHITE` | ✅ |
| 8-ball | `BLACK` | `BLACK` | ✅ |
| Solid (full) ball, e.g. ball 1 | `YELLOW` | `YELLOW` | ✅ |
| Striped ball, e.g. ball 9 | `YELLOW_STRIPE` | `YELLOW_STRIPE` | ✅ |

### Full color list

Solid balls (1–7): `YELLOW`, `BLUE`, `RED`, `PURPLE`, `ORANGE`, `GREEN`, `MAROON`  
Striped balls (9–15): `YELLOW_STRIPE`, `BLUE_STRIPE`, `RED_STRIPE`, `PURPLE_STRIPE`, `ORANGE_STRIPE`, `GREEN_STRIPE`, `MAROON_STRIPE`  
Special: `WHITE` (cue ball), `BLACK` (8-ball)

The color-to-number mapping is defined in `Referee.gd → colour_to_number()`. The corresponding mapping on the Simulation side is in `src/Simulation/scenes/DataSender.gd → BALL_COLOR_MAP`.

### How to verify

If you need to re-verify the color mapping (for example after changing protobuf definitions or the bridge), follow these steps:

**1. Start the bridge and MQTT broker** (Docker)

```bash
cd src/SimulationAssistant
docker compose up
```

Leave this terminal running. You should see `mqtt-broker` and `udp-mqtt-bridge` in the output.

**2. Enable UDP mode in the Simulation**

Open `src/Simulation/scenes/DataSender.gd` and set:

```gdscript
var use_udp := true
```

**3. Add a debug print in the Referee**

Open `src/Game_2.0/Referee/Referee.gd`, find `on_ball_pocketed()` and replace `print(color)` with:

```gdscript
print("[POCKET] Received color: '", color, "'")
```

**4. Run both Godot projects at the same time**

- Open `src/Game_2.0/project.godot` in one Godot window, press **F5**, select players and start an Eight Ball game.
- Open `src/Simulation/project.godot` in another Godot window and press **F5**.

**5. Pocket one ball of each type from the Simulation**

In the Simulation window:
- Press **C** to enable Creative Mode.
- Click a ball, then drag it into any pocket.
- Watch the Game_2.0 Output console for the `[POCKET] Received color: '...'` line.

Pocket at least these four balls and confirm the received color matches the table above:
- Cue ball (white) → expect `WHITE`
- 8-ball (black) → expect `BLACK`
- Ball 1 (yellow solid) → expect `YELLOW`
- Ball 9 (yellow stripe) → expect `YELLOW_STRIPE`

**6. Revert the debug print and clean up**

- Change `print("[POCKET] Received color: '", color, "'")` back to `print(color)`
- Stop Docker with `Ctrl + C` in the docker terminal

If any color doesn't match, the mismatch must be fixed in either `DataSender.gd` (Simulation) or `Referee.gd → colour_to_number()` (Game_2.0) before other Eight Ball scenario tickets (Issues 2, 3, 5) can rely on it.

## Eight Ball Scenario: Wrong First Hit

The Simulation provides `eight_ball_wrong_first_hit` (key `5`) — cue ball lined up with a stripe ball directly in front and solid balls behind it.

**Expected behavior:** when fired straight, the cue hits the stripe first. The Observer emits `first_ball("WHITE")` and `second_ball("YELLOW_STRIPE")`. The Referee sets `own_first = false` if the active player belongs to the opposite group (e.g. FULL player hits a stripe), which `compare()` detects as a foul and switches turns.

**Limitation:** during the open-table phase (player color is `NONE`), no foul is registered. At least one ball must be pocketed first so the player is assigned `FULL` or `STRIPED`.

**Verified result:** with L=FULL hitting `YELLOW_STRIPE` first, the console shows the turn switching from L to M, confirming the foul was registered.

## Additonal Documentations
Each major component or system in this project includes a dedicated `README.md` file located in tis respective folder. 
These files provide detailed explanations to that part of the project.

Refer to the following for more in-depth documentation:

- [Referee](./Referee/README.md) - Handles game logic evaluation by comparing actual events with game rules, managing turn flow, player bonuses, and scoring
- [Gameboard](./Gameboard/README.md) - Explains how the game state is tracked, including ball movement, pocket detection, and turn handling
- [Helper-Window](./ui-skeleton/scenes/HelperScreen/README.md) - Describes the UI window used to assist players during gameplay
- [Player-Selection](./ui-skeleton/Readme.md) - Details the player selection and creation interface
- [Ranking](./Rankings/README.md) - Outlines how the ranking system works and how scores are managed
- [MQTT](./addons/mqtt/README.md) - Explains the MQTT integration used to receive tracking data
- [Protobuf](./addons/protobuf/README.md) - Refers to the used github project
- [Ruleset](./Rulesets/README.md) - Expalins how Rules can be set

## Project Structure

![UML](./PSE.svg)
