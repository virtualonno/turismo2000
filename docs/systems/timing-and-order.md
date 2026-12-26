# Timing and order

`RaceSimulation` separates three clocks: the 60 Hz festival countdown (`RaceContext::timeRemaining`), the 3,000-unit/s
simulation clock (`race->clock`, advancing by `CLOCK_STEP = 50` per step so `clock / 3` equals elapsed milliseconds),
and each vehicle's scaled Q16 integration step (`vehicle->timeStep = (car->timeScale * FRAME_TIME) >> 12`, nominal
`FRAME_TIME = 1092`). Default race rules live in `g_defaultRaceSettings` at `0x0028f130` (4 bytes into
`src/physics/default_race_settings.cpp`), configuring four timed sectors (`RACE_SECTORS = 4`), six cars, `scaleByNeighbour = 1`,
`basePercent = 100`, `slowdownPercent = 10` (`10–20 m`), and `boostPercent = 10` (`15–30 m`).

## Per-step execution order (`stepRaceSimulation()`)

`stepRaceSimulation()` (`src/race/race_step.cpp`) executes all vehicles in strict stage order rather than stepping one
car from start to finish:

```mermaid
flowchart TD
  F["1. for each car: updateVehicleControlsAndForces()"] --> C["2. updateCarCollisions() [wall sweep, car pairs, proximity]"]
  C --> M["3. for each car: updateVehicleMotionAndOrientation()"]
  M --> P["4. updateRaceTrackProgress() [in race->order[], processLapAndSplitCrossings()]"]
  P --> CLK["5. advanceRaceClock() [race->clock += 50]"]
  CLK --> ORD["6. updateRacePositions() [insertion sort via compareCarProgress()]"]
  ORD --> GAP{"7. settings.scaleByNeighbour?"}
  GAP -->|"0"| GP["adjustTimeScaleForGap(player, car[i])"]
  GAP -->|"1 (default 0x0028f130)"| GN["adjustTimeScaleForGap(next car in race->order, car)"]
  GP --> V["8. for each car: updateVehicleVibration()"]
  GN --> V
```

Because `updateRaceTrackProgress()` runs **before** `advanceRaceClock()`, sector and lap crossing interpolations read
`race->clock` at the start of the 50-unit step.

## Sector splits, start-line wraps, ranking, and catch-up scaling

- **Sector boundaries (`getSectorDistance()`):** returns `getCourseLengthFixed(race) * (sector + 1) / 4` for sectors
  `0, 1, 2` and `-1` for sector `3` (which ends at the start line). On a 1,000 m course (Q16 `1000 << 16`), sector ends
  are 250 m, 500 m, 750 m, and `-1`.
- **Wrap detection (`processLapAndSplitCrossings()`):** a jump of strictly more than half a lap (`previous + length/2 < current`
  backwards, or `current + length/2 < previous` forwards) marks a start-line crossing; a jump of **exactly** half a lap
  is not a wrap. Backward crossing sets `LAP_BEFORE_START`; forward crossing clears `LAP_BEFORE_START`, advances lap
  `0 -> 1` without timing on a standing start, or interpolates `delta = (length - previous) * 50 / (length - previous + current)`
  and calls the empty `handleLapCompletion()` hook ([findings.md](../findings.md)).
- **Sector insertion quirk:** `recordSectorCrossing()` shifts `sectorTimes[sector]` without shifting
  `sectorCars[sector]` when inserting an earlier same-lap time ([findings.md](../findings.md)).
- **Ranking (`updateRacePositions()`):** sorts `race->order[0..vehicleCount-1]` by insertion sort using
  `compareCarProgress()` (which compares `getAdjustedLap()`, then `linePosition` if unfinished or `lapStartTime` if
  finished). The loop moves an entry only while `compareCarProgress() < 0`, so exact ties keep their prior order.
- **Gap scaling (`adjustTimeScaleForGap()`):** computes `(laps, distance)` via `getCarProgressDifference()` (which adds
  course length on both opposite-sign lap/distance branches, see [findings.md](../findings.md)), calls
  `setTrailingTimeScale()` or `setLeadingTimeScale()`, and multiplies by `gapScale.base >> 12`. `updateVehicleTimeStep()`
  then updates `vehicle->timeStep` and `car->inverseTimeStep = (FRAME_RATE << 24) / scale`.

## Worked timing and gap-scaling traces

1. **Sector split interpolation:** on a 1,000 m lap, sector 0 ends at 250 m (`split = 250 << 16`). For an unfinished
   car on lap 1, sector 0, not before start, moving from 249 m (`previous`) to 251 m (`current`) at `race->clock = 3000`:
   - `previous < split && current >= split` holds.
   - `delta = (250 - 249) * 50 / (251 - 249) = 25` clock units.
   - Crossing timestamp is `(3000 + 25) / 3 = 1008` ms (computed before `advanceRaceClock()` adds 50).
   - Starting **on** the split (`previous = 250`, `current = 251`) fails `previous < split` and does not trigger the
     sector crossing.
2. **Default 10% catch-up boost (`configureGapTimeScaling()`, `setTrailingTimeScale()`):** from `g_defaultRaceSettings`:
   - `boostStart = 15 << 16` (15 m), `boostFull = 3 * (10 << 16) = 30 << 16` (30 m), `boost = (10 << 12) / 100 = 409`,
     and `base = (100 << 12) / 100 = 4096`.
   - For a non-pit trailing car (`laps = 0`) at `distance = 15 m`: `distance > boostStart` is false, so `scale = 4096`.
   - At `distance = 30 m`: `distance >= boostFull` is true, so `scale = 4096 + 409 = 4505` before multiplying by
     `base = 4096 >> 12` (`4505` unchanged).
   - If `car->lapFlags & LAP_IN_PIT_LANE` is set, `setTrailingTimeScale()` returns `4096` regardless of distance.

Proof: `src/race/race_step.cpp`, `getCourseLengthFixed()`, `getSectorDistance()`, `stepRaceSimulation()`; `src/race/race_timing.cpp`, `recordSectorCrossing()`, `processLapAndSplitCrossings()`, `updateRaceTrackProgress()`, `advanceRaceClock()`; `src/race/race_order.cpp`, `getAdjustedLap()`, `getCarProgressDifference()`, `compareCarProgress()`, `updateRacePositions()`; `src/race/race_gaps.cpp`, `configureGapTimeScaling()`, `setTrailingTimeScale()`, `setLeadingTimeScale()`, `adjustTimeScaleForGap()`, `updateVehicleTimeStep()`; `src/race/lap_time.cpp`, `recordSplitTime()`, `handleLapCompletion()`, `formatLapTime()`; `include/race/race_simulation.h`, `include/physics/car_physics.h`; `src/physics/default_race_settings.cpp`.
