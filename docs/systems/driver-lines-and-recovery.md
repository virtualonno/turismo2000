# Driver lines and recovery

Computer-controlled cars follow pre-authored splines loaded from `oldcourse/seattle.ene` into `EnemyLines`
(`include/ai/enemy_lines.h`): seven line slots (`LINE_KINDS = 7`) of 40-byte `EnemyLinePoint` records indexed in Q16
course distance, backed by the fallback preference table `g_courseLineFallbackOrder` (`0x0028e8b8` in
`src/ai/enemy_line.cpp`). `src/ai/enemy_line.cpp`, `src/physics/vehicle_settings.cpp`, `src/ai/ai_driver.cpp`,
`src/ai/ai_line_control.cpp`, and `src/race/vehicle_stubs.cpp` convert, select, and track these lines.

## Initialization, fallback order, and control pipeline

During `initializeRaceSimulation()`, `initializeEnemyLines()` negates a positive `lines->version` once, walks
`g_courseLineInitializationOrder`, relocates non-pit byte offsets, negates `x` and `y`, adds `2048` (180 degrees) to
`heading`, traces track sections (`traceCourseLineSegmentSection()`), and samples surface height/slope
(`sampleCourseLineSurface()`). Both `LINE_PIT_IN` and `LINE_PIT_STOP` execute `continue` before relocation or point
conversion ([findings.md](../findings.md)). `selectAvailableCourseLine()` walks `g_courseLineFallbackOrder[line]` to
pick the first non-null slot.

```mermaid
flowchart TD
  INIT["initializeEnemyLines(): negate version > 0 -> relocate & flip non-pit slots (skip LINE_PIT_IN, LINE_PIT_STOP)"]
  CTL["updateVehicleControls()"] -->|"player"| PL["RaceInput::read()"]
  CTL -->|"AI or AI drivingMode"| AI["updateAiDriver() -> updateAiDrivingControls()"]
  AI --> BRK["updateAiBrakingAndThrottleScale() -> segment speed & passing rule"]
  BRK --> LA{"lookahead selection (Q16 m)"}
  LA -->|"AI_MODE_PIT_SERVICE"| L1["5 << 16 (5 m)"]
  LA -->|"AI_MODE_PIT_EXIT && shortLookahead"| L2["20 << 16 (20 m)"]
  LA -->|"recoveryState == RECOVERY_BACKWARDS"| L3["10 << 16 (10 m)"]
  LA -->|"recoveryState > RECOVERY_BACKWARDS"| L4["40 << 16 (40 m)"]
  LA -->|"normal"| L5["interpolateLookahead(aiSettings, car->speed)"]
  L1 --> VEC["computeLookaheadVector() -> target heading (ATAN2_Q12_BY_PI) -> signed angle error -> steer & recovery FSM"]
  L2 --> VEC
  L3 --> VEC
  L4 --> VEC
  L5 --> VEC
```

## Passing, recovery, and pit branches in code

- **Lookahead interpolation (`computeLookaheadVector()`):** queries `interpolateCourseLinePosition()` (or
  `interpolatePitLinePosition()` on `LINE_PIT_STOP`) at `car->linePosition + offset`, extending `offset` by `0x10000`
  (1 m) up to nine times if the sampled point lies closer than 5 m (`5 << 12`).
- **Recovery state machine (`updateAiDrivingControls()`):** tracks `RECOVERY_NONE`, `RECOVERY_BACKWARDS`, and
  `RECOVERY_FORWARDS`. In normal driving, heading error `> DEGREES(80)` triggers `RECOVERY_FORWARDS`, while front-corner
  wall contact (`wallContactMask == CONTACT_FRONT_CORNERS`) triggers `RECOVERY_BACKWARDS`. Backwards recovery clears
  to `RECOVERY_NONE` when `error < DEGREES(10)` and `speed > 30 * KMH`, transitions to `RECOVERY_FORWARDS` at lower
  speed or rear-corner contact, and adjusts the drive/reverse angle threshold dynamically between 10° and 60°.
- **Passing and pit code scope:** `updateAiDrivingControls()` contains line-switch branches (`selectLeftPassingLine()`,
  `selectRightPassingLine()`, `selectReturnLine()`, governed by `arePassingSidesSwapped()` on `LINE_EMERGENCY`) and
  pit-service / pit-exit speed rules (`AI_MODE_PIT_ENTRY`, `AI_MODE_PIT_SERVICE`, `AI_MODE_PIT_EXIT`). These branches
  exist in compiled code; because `initializeEnemyLines()` skips both pit slots and `isDistanceInPitLane()` always
  returns `0`, their presence is not evidence that the demo executes a pit stop.

## Worked lookahead boundary trace

`interpolateLookahead()` (`src/ai/ai_line_control.cpp`) computes `t = ((long)lookaheadScale * speed) >> 12`, clamps
to `[0, 4096]`, and linearly interpolates between `minimumLookahead` and `maximumLookahead` (both Q16 metres). With
`minimumLookahead = 10 << 16` (10 m), `maximumLookahead = 30 << 16` (30 m), and `lookaheadScale = 2048`:

1. `speed <= 0`: returns `minimumLookahead` (`10 m`) immediately.
2. `speed = 4096`: `t = (2048 * 4096) >> 12 = 2048` (0.5), returning `10 + 0.5 * (30 - 10) = 20 m`.
3. `speed = 8192`: `t = (2048 * 8192) >> 12 = 4096 >= 4096`, saturating at `maximumLookahead` (`30 m`).
4. **Override priority in `updateAiDrivingControls()`:** `AI_MODE_PIT_SERVICE` takes precedence and forces `5 m` even
   if `recoveryState` is set; otherwise `RECOVERY_BACKWARDS` forces `10 m` and `RECOVERY_FORWARDS` forces `40 m`
   before `interpolateLookahead()` is reached.

Proof: `src/ai/enemy_line.cpp`, `initializeEnemyLines()`, `selectAvailableCourseLine()`; `src/physics/vehicle_settings.cpp`, `loadAiDriverSettings()`; `src/ai/ai_driver.cpp`, `updateAiDriver()`; `src/ai/ai_line_control.cpp`, `interpolateLookahead()`, `computeLookaheadVector()`, `updateAiBrakingAndThrottleScale()`, `updateAiDrivingControls()`, `setCarDrivingMode()`; `src/race/vehicle_stubs.cpp`; `include/ai/enemy_lines.h`, `include/physics/car_state.h`, `include/physics/car_physics.h`; `src/ai/enemy_line.cpp`, `g_courseLineFallbackOrder`.
