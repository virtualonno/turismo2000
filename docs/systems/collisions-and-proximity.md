# Collisions and proximity

`updateCarCollisions()` (`src/physics/collision_step.cpp`) runs once per simulation step after forces produce
`car->motionDelta` and before suspension/motion integration. It separates static track-wall sweeps from dynamic
car-to-car impulse/overlap resolution and unordered pairwise proximity tracking across `src/physics/body_corners.cpp`,
`src/physics/course_sweep.cpp`, `src/physics/collision_step.cpp`, `src/physics/collision_grid.cpp`, `src/physics/car_proximity.cpp`,
`src/physics/distance_approx.cpp`, and `src/race/course_loader.cpp` (`include/race/course.h`, `include/physics/car_state.h`,
`include/race/race_simulation.h`).

## Wall sweep, car pairs, and impact timers

```mermaid
flowchart TD
  C["updateCarCollisions() -> clear collisionFlags & proximity for all cars"] --> W["for each car: advanceAndTestWallContact(motionDelta, mode=0)"]
  W --> P["probeCornerWallHits(): 4 x RaceCourse::traceWalls() [corners << 4, z = -y, fraction 0x1000 = miss]"]
  P -->|"mask == 0"| DEC["wallImpact = max(0, wallImpact - 22), impactStrength = 0"]
  P -->|"mask != 0"| RES["collisionFlags |= COLLISION_WALL -> resolveWallImpact() -> re-sweep remaining time (mode=1)"]
  DEC --> CC["updateAllCollisionCorners() -> detectCarPairCollisions() -> resolveCarCollisionImpulses()"]
  RES --> CC
  CC --> OV["refreshImpactedCarCorners() -> computeCarOverlapCorrections()"]
  OV --> PR["for i < j (15 pairs at 6 cars): updateCarPairProximity()"]
  PR --> IM["for each car with impactStrength > 0: clamp 4096; mode-class-1 penalty check; if impactTimer < 36 -> 60"]
```

- **Four-corner world sweep (`advanceAndTestWallContact()`, `probeCornerWallHits()`):** applies `delta[0..2]` and
  `delta[3]` (yaw), flips `cornerBufferIndex`, recomputes the four body corners (`computeCarWorldCorners()`), and
  builds four `CourseWallQuery` segments from previous to current corners, converting Q12 `(x, y)` to Q16 `(x << 4, 0, -(y << 4))`.
  Each `RaceCourse::traceWalls()` -> `traceCourseWalls()` searches the car's nearest section plus one `previous` and one
  `next` neighbour, initializing `query->fraction = 4096` (`0x1000` = no hit).
- **Wall impact response (`resolveWallImpact()`):** projects horizontal velocity onto `car->wallDirection`, scales
  upward `velocity[2]` when `velocity[2] > 4096`, computes `impactStrength = (normalDelta * 41) >> 12` when speed
  exceeds `2 * KMH`, attenuates velocity via `g_wallImpactSpeedRetention` when a stronger impact arrives, and runs a
  second wall sweep (`mode = 1`) for the unconsumed step fraction `4096 - fraction`.
- **Car-pair collisions and proximity:** `updateAllCollisionCorners()`, `detectCarPairCollisions()`,
  `resolveCarCollisionImpulses()`, `refreshImpactedCarCorners()`, and `computeCarOverlapCorrections()`
  (`src/physics/collision_grid.cpp`) resolve car-to-car contacts and store separation impulses in `car->overlapCorrection`.
  At full six-car count, the double loop `for (i < j)` evaluates `6 × 5 / 2 = 15` unordered pairs in
  `updateCarPairProximity()` (`src/physics/car_proximity.cpp`).
- **Impact penalty and timer:** for any car with `impactStrength > 0`, `impactStrength` clamps at `4096`; the penalty
  branch (`getCarModeRuleClass(car) == 1 && !car->penaltyFlags && impactStrength > 4096 / 6`) cannot execute because
  `getCarModeRuleClass()` returns `0` ([findings.md](../findings.md)); independently, `impactTimer < 36`
  (`FRAME_RATE * 3 / 5`) promotes `impactTimer` to `60` (`FRAME_RATE`).

## Worked corner-sweep tie-breaking trace

In `probeCornerWallHits()` (`src/physics/course_sweep.cpp`), the selection loop checks `hit != 4096` and updates `least`
and `index` strictly when `hit < least` — it selects the **earliest fraction** (smallest `hit`), not a wall angle:

1. **Tied minimum hit:** given corner fractions `[4096, 1024, 1024, 2048]`:
   - Corner 0 (`4096`): miss; `mask = 0x00`, `least = 4096`, `index = 0`.
   - Corner 1 (`1024`): sets bit 1 (`mask = 0x02`); `1024 < 4096` sets `least = 1024`, `index = 1`.
   - Corner 2 (`1024`): sets bit 2 (`mask = 0x06`); `1024 < 1024` is false, so `index` remains `1` (retaining corner 1's
     `wallDirection`, not corner 2's).
   - Corner 3 (`2048`): sets bit 3 (`mask = 0x0e`); `2048 < 1024` is false.
   - Returns `mask = 0x0e`, `*fraction = 1024`, `*corner = 1`, and copies `queries[1].directionX/Y` into
     `car->wallDirection`.
2. **All misses:** given `[4096, 4096, 4096, 4096]`, returns `mask = 0`, `*fraction = 4096`, and `*corner = 0` without
   modifying `car->wallDirection`.

Proof: `src/physics/body_corners.cpp`, `computeCarWorldCorners()`; `src/physics/course_sweep.cpp`, `probeCornerWallHits()`; `src/physics/collision_step.cpp`, `advanceAndTestWallContact()`, `resolveWallImpact()`, `updateCarCollisions()`; `src/physics/collision_grid.cpp`, `detectCarPairCollisions()`, `resolveCarCollisionImpulses()`, `computeCarOverlapCorrections()`; `src/physics/car_proximity.cpp`, `updateCarPairProximity()`; `src/physics/distance_approx.cpp`, `approximateDistance2D()`; `src/race/course_loader.cpp`, `RaceCourse::traceWalls()`; `include/race/course.h`, `include/physics/car_state.h`, `include/race/race_simulation.h`.
