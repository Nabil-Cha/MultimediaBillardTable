# Eight Ball Game Logic Sprint Issues

## Sprint Goal

Make Eight Ball rule behavior testable through deterministic Simulation scenarios without needing the real billiard table.

The Simulation Team should provide deterministic Eight Ball situations that help `Game_2.0` validate its existing referee, observer, pocket, and turn logic.

## Existing Eight Ball Rule Flags

The previous team already defined these Eight Ball rule flags in `src/Game_2.0/Rulesets/EightBallRuleset.gd`:

```text
white_first
own_first
white_pocketed
own_pocketed
black_pocketed
ball_off_table
wrong_ball_touched
```

The new sprint issues should focus on creating simulation scenarios that trigger and verify these flags.

## Issue Count

This sprint contains 8 issues total.

## Dependency Order

Some issues can run in parallel, but the scenario implementation issues need a shared base first.

| Phase | Issues | Why |
|---|---|---|
| 1 | Issue 1: Scenario Preset Framework | Defines how scenarios are stored, loaded, named, and triggered. Other scenario tickets should use this structure. |
| 1 | Issue 8: Verify Pocket Event Color Mapping | Confirms that pocket events for white, black, solids, and stripes arrive correctly in `Game_2.0`. Pocket-based scenarios depend on this. |
| 2 | Issues 2-6: Eight Ball Rule Scenarios | These implement the actual rule test cases using the shared preset framework. |
| 3 | Issue 7: Documentation | Final documentation should be completed after implemented scenarios and expected behavior are known. |

Recommended minimum order:

```text
Issue 1 -> Issue 8 -> Issues 2-6 -> Issue 7
```

## Sprint Issues

### Issue 1: Add Eight Ball Scenario Preset Framework

**Type:** Simulation Feature  
**Priority:** High  
**Goal:** Add a reusable way to load predefined Eight Ball scenarios in the Simulation.

**Prerequisite:** None. This is the foundation issue.

**Description:**  
The Simulation already creates an Eight Ball rack. Extend this so the team can load named scenarios for rule testing.

**Acceptance Criteria:**

- Simulation has a list of named Eight Ball scenarios.
- A scenario can place balls at deterministic positions.
- Scenario loading does not require random shuffling.
- Loading the same scenario always creates the same ball positions.
- Random rack shuffle is disabled when a named scenario is loaded.
- Existing normal Eight Ball setup still works.
- README documents how to load the scenarios.

**Example Scenarios:**

```text
eight_ball_normal_break
eight_ball_cue_scratch
eight_ball_wrong_first_hit
eight_ball_black_pocketed_early
eight_ball_legal_own_ball_pocketed
```

---

### Issue 2: Simulate Legal Own-Ball Pocket

**Type:** Game Logic Simulation  
**Priority:** High  
**Goal:** Test the successful Eight Ball case where a player hits and pockets their own ball.

**Prerequisites:**

- Issue 1: Add Eight Ball Scenario Preset Framework
- Issue 8: Verify Pocket Event Color Mapping

**Related Rule Flags:**

```text
white_first = true
own_first = true
own_pocketed = true
white_pocketed = false
black_pocketed = false
```

**Acceptance Criteria:**

- Scenario can be loaded from the Simulation.
- Cue ball hits an own ball first.
- Simulation sends a pocket event for that own ball.
- `Game_2.0` receives the pocket event.
- Referee treats the turn as legal.
- Expected behavior is documented.

**Definition of Done:**

- Scenario is deterministic and repeatable.
- Scenario works through the normal `Simulation -> bridge -> MQTT -> Game_2.0` path.
- Game behavior is documented.

---

### Issue 3: Simulate Cue Ball Scratch

**Type:** Game Logic Simulation  
**Priority:** High  
**Goal:** Test the Eight Ball foul case where the white ball is pocketed.

**Prerequisites:**

- Issue 1: Add Eight Ball Scenario Preset Framework
- Issue 8: Verify Pocket Event Color Mapping

**Related Rule Flags:**

```text
white_pocketed = true
```

**Acceptance Criteria:**

- Scenario can be loaded from the Simulation.
- Simulation sends a pocket event for the cue ball.
- `Game_2.0` receives the event as `WHITE`.
- Referee marks the turn as invalid/foul.
- Turn changes according to existing `Game_2.0` logic.
- Expected behavior is documented.

**Definition of Done:**

- Cue ball scratch scenario is deterministic.
- The scenario can be repeated without manual ball setup.
- Game response is documented.

---

### Issue 4: Simulate Wrong First Ball Hit

**Type:** Game Logic Simulation  
**Priority:** High  
**Goal:** Test the Eight Ball foul case where the player hits the wrong ball first.

**Prerequisites:**

- Issue 1: Add Eight Ball Scenario Preset Framework

**Related Rule Flags:**

```text
own_first = false
wrong_ball_touched = true
```

**Acceptance Criteria:**

- Scenario can be loaded from the Simulation.
- Cue ball hits an opponent ball first.
- Game observer detects the first and second moving balls correctly.
- Referee marks the turn as invalid/foul.
- Scenario is deterministic and repeatable.
- Expected behavior is documented.

**Definition of Done:**

- Scenario reliably triggers the wrong-first-hit condition.
- Scenario works without random rack placement.
- Game response is documented.

---

### Issue 5: Simulate Black Ball Pocketed Too Early

**Type:** Game Logic Simulation  
**Priority:** High  
**Goal:** Test the losing condition where the black ball is pocketed before the player clears their group.

**Prerequisites:**

- Issue 1: Add Eight Ball Scenario Preset Framework
- Issue 8: Verify Pocket Event Color Mapping

**Related Rule Flags:**

```text
black_pocketed = true
```

**Acceptance Criteria:**

- Scenario can be loaded from the Simulation.
- Scenario starts with remaining solids/stripes still on the table.
- Simulation sends a pocket event for the black ball.
- `Game_2.0` receives the event as `BLACK`.
- Referee triggers the expected loss behavior.
- Expected result is documented.

**Definition of Done:**

- Black-ball-early scenario is deterministic.
- Game receives the black ball pocket event correctly.
- Loss behavior is documented.

---

### Issue 6: Simulate Ball Off Table / Out of Bounds

**Type:** Game Logic Simulation  
**Priority:** Medium  
**Goal:** Test the Eight Ball foul case for a ball leaving the valid table area.

**Prerequisites:**

- Issue 1: Add Eight Ball Scenario Preset Framework
- Agreement with Game Team on how missing/out-of-bounds balls should be represented in the tracking frame.

**Related Rule Flags:**

```text
ball_off_table = true
```

**Acceptance Criteria:**

- Scenario can be loaded from the Simulation.
- Simulation sends a frame where one non-pocketed ball is outside the valid table area or missing according to the agreed protocol.
- Observer detects the out-of-bounds condition.
- Referee marks the turn as invalid/foul.
- Expected protocol behavior is documented.

**Definition of Done:**

- Team agrees how out-of-bounds is represented.
- Scenario reliably triggers the `ball_off_table` path.
- Behavior is documented for future real-table testing.

---

### Issue 7: Document Eight Ball Simulation Test Cases

**Type:** Documentation  
**Priority:** Medium  
**Goal:** Give the Game Team a clear list of Eight Ball situations they can test with the Simulation.

**Prerequisites:**

- Issue 1: Add Eight Ball Scenario Preset Framework
- At least four implemented scenario issues from Issues 2-6

**Acceptance Criteria:**

- Documentation lists all available Eight Ball scenarios.
- Each scenario has expected `Game_2.0` behavior.
- Documentation explains startup order:

```text
Docker/Mosquitto/Bridge -> Game_2.0 -> Simulation
```

- Documentation explains which MQTT topic and UDP port are used.
- Documentation explains how to load each scenario.
- Documentation explains where scenario/debug output is shown, for example console logs.

**Definition of Done:**

- A new team member can run the scenarios from the documentation.
- Expected referee behavior is documented per scenario.
- Documentation is linked from the Simulation README or sprint issue file.

---

### Issue 8: Verify Pocket Event Color Mapping

**Type:** Protocol Compatibility  
**Priority:** High  
**Goal:** Ensure Simulation pocket events arrive in `Game_2.0` with the correct ball color.

**Description:**  
Several Eight Ball scenarios depend on pocket events. Before implementing pocket-based scenarios, verify that the Simulation sends pocket event colors in the format `Game_2.0` expects.

**Prerequisites:** None. This can be done in parallel with Issue 1.

**Acceptance Criteria:**

- Cue ball pocket event is received as `WHITE`.
- Black ball pocket event is received as `BLACK`.
- At least one solid ball pocket event is received as the correct solid color.
- At least one striped ball pocket event is received as the correct striped color.
- Any mismatch between Simulation and `Game_2.0` color mapping is documented or fixed.
- Result is documented so Issues 2, 3, and 5 can rely on it.

**Definition of Done:**

- Pocket color mapping is verified through the normal `Simulation -> bridge -> MQTT -> Game_2.0` path.
- Mapping problems are fixed or documented as follow-up issues.
- Other scenario tickets can rely on the verified mapping.

---

## Suggested Sprint Split

| Developer | Issue |
|---|---|
| Dev A | Issue 1: Scenario preset framework |
| Dev B | Issue 8: Pocket event color mapping |
| Dev C | Issue 2 and Issue 3: Legal own-ball pocket and cue scratch |
| Dev D | Issue 4: Wrong first hit |
| Dev E | Issue 5 and Issue 6: Black ball early and ball off table |
| Dev F | Issue 7: Documentation |

## Definition of Done for the Sprint

- At least four Eight Ball scenarios can be triggered from the Simulation.
- Each scenario produces deterministic tracking data.
- `Game_2.0` receives the simulated data through the normal bridge/MQTT path.
- Expected referee behavior is documented for every implemented scenario.
- No physical table is required to test the implemented Eight Ball cases.
