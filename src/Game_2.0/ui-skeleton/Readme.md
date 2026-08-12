# player-selection.gd

A Godot `Control` script for selecting and managing two players in a pool game UI.  
Stores names persistently in `user://players.cfg`, supports adding/removing entries, and transitions between scenes.

---

## Script Header & State

- **Extends:** `Control`  
- **Constants:**  
  - `SAVE_PATH` – path to the `ConfigFile` (`user://players.cfg`)  
- **Variables:**  
  - `current_player_selection` – 0 = choosing Player One, 1 = choosing Player Two  
  - `player_one` / `player_two` – strings holding the selected names  

---

## Node References (onready)

- **playerlist_container** – container for existing player buttons  
- **name_input** – `LineEdit` inside the “Add Player” popup  
- **confirm_button** – button that confirms a new name  
- **popup** – the popup dialog for name entry  

---

## Initialization

### `_ready()`
- Attempts to load saved names from `SAVE_PATH`.  
- If loading fails, logs a warning and continues.  
- Calls `load_names()` to populate UI.

---

## Loading & Saving

### `load_names()`
1. Opens `ConfigFile` at `SAVE_PATH`.  
2. Reads the integer `count` under the `[players]` section.  
3. Iterates indices 0…count‑1, reading each `<index>_name`.  
4. For non‑empty names, calls `_add_player_entry(name)`.

### `save_names()`
1. Creates/clears a new `ConfigFile`.  
2. Walks through each `HBoxContainer` child of `playerlist_container`.  
3. Extracts the button text and writes it back to `[players]/<index>_name`.  
4. Records the total `count` and saves to disk, logging on failure.

---

## Navigation Handlers

- **Back Button** → `_on_back_pressed()`: swaps back to the main menu scene.  
- **Next Button** → `_on_next_pressed()`:  
  1. Validates both `player_one` and `player_two` are set.  
  2. Highlights any missing selection in red and logs an error.  
  3. If valid, adds both names to `GameManager`, updates `PlayerNames`, and advances to the one‑pocket setup scene.

---

## Player Entry Management

### `_add_player_entry(name)`
- Logs the addition.  
- Creates an `HBoxContainer` row with:  
  1. A button labeled with the player’s name (selects on press).  
  2. A flexible spacer.  
  3. A red “X” delete button (removes on press).  
- Adds the row to `playerlist_container`.

### `_on_player_button_pressed(button)`
- Sets the pressed button’s text as `player_one` or `player_two` via `_set_selected_player()`.

### `_on_delete_button_pressed(button)`
- Logs the deletion.  
- Removes its parent row from the UI.  
- Waits one frame, then calls `save_names()` to update storage.

---

## Selection Logic

### `_set_selected_player(name)`
- If selecting Player One:  
  - Assigns `player_one`, flips `current_player_selection` to 1, updates label color/text.  
- Else:  
  - Assigns `player_two`, updates the second label.

---

## Adding New Names

### `_on_add_pressed()`
- Hides any open popups.  
- Clears `name_input`.  
- Positions and shows the “Add Player” popup.

### `_on_confirmbutton_pressed()`
- Reads and trims `name_input`.  
- If non‑empty: logs and invokes `_add_player_entry()` + `save_names()`.  
- Hides the popup otherwise.

### `_hide_every_popup(node = null)`
- Recursively traverses the scene tree to hide all `Popup` nodes.

---
