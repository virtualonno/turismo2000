# Body motion and feedback

After `updateCarCollisions()` adjusts world translation and yaw, `updateVehicleMotionAndOrientation()`
(`src/physics/suspension_motion.cpp`) probes the road surface beneath all four wheels, integrates suspension spring/damper
forces and body pitch/roll/heave, corrects bottomed-out wheels, updates tire feedback and camera smoothing, converts
Q12 simulation coordinates `(x, y, z)` (`+z` up) to renderer metres `(x, z, -y)` (`+y` up), and emits tire smoke.
Controller vibration (`updateVehicleVibration()`, `src/physics/steering_feedback.cpp`) runs separately at the end of
`stepRaceSimulation()` after ranking and gap scaling.

## Coordinate conventions and per-step flow

All simulation positions live in Q12 metres (`4096 = 1 m`), headings/pitch/roll mask to `0x0fff` (4,096 units per turn),
and velocities integrate with Q16 `vehicle->timeStep`. Course height queries convert wheel world coordinates by shifting
left by 4 (`Q12 -> Q16`) and swapping `(x, y, z) -> (x, z, -y)` (`updateWheelSurfaces()` in `src/physics/suspension.cpp`).

```mermaid
flowchart TD
  A["updateVehicleMotionAndOrientation()"] --> W["computeWheelPlanarOffsets() -> updateWheelGroundSpeeds() -> updateWheelSurfaces() [4 probes]"]
  W --> S["updateSuspensionLengths() -> updateSuspensionForces() [spring, damper, anti-roll, aero, load transfer]"]
  S --> B["integrateBodyMotion() [applyPitLift()=0; pitch/roll/heave; lean clamp +-512]"]
  B --> C["correctExcessiveCompression() [lift & tilt bottomed wheels, project velocity to ground]"]
  C --> F["updateVehicleFeedback() -> updateSmoothedYawAndPitch() -> computeWheelOffsets() -> buildOrientationAxesQ12()"]
  F --> G["updateGroundPoseFromWheels() -> updateWheelSpinAndAxleSpeeds() -> updateVehicleRenderPose() -> emitTireSmoke()"]
  LAT["later in stepRaceSimulation(): after updateRacePositions() + gap scaling"] --> VIB["updateVehicleVibration()"]
```

- **Suspension and body lean (`src/physics/suspension.cpp`):** `updateWheelSuspensionForce()` computes nonlinear bump-stop
  spring force and square-root bound/rebound damping (`computeDamperForce()`), clamping wheel load at `0` when
  airborne. `integrateBodyMotion()` short-circuits on `AI_MODE_STOPPED` or `applyPitLift()` (which always returns `0`,
  leaving `evaluatePitLift()`'s 300-frame curve unused on this edge). As documented in [findings.md](../findings.md),
  roll spring torque uses track-derived `rollGains`, whereas roll damping mistakenly multiplies by axle-derived
  `pitchGains`. Both pitch and roll velocities zero on strict sign reversal, clamp to `[-16384, 16383]`
  (`MAXIMUM_BODY_VELOCITY`), and clear to `0` if angle exceeds `±512` (`±DEGREES(45)`).
- **Compression floor (`correctExcessiveCompression()`):** when any wheel bottoms out (`compressionMask & 15`), lifts
  `position[2]`, tilts `roll` and `pitch` via `ATAN2_Q12_BY_PI`, rebuilds orientation axes, and clamps downward vertical
  velocity against the ground plane projection.

## Worked coordinate, render-pose, and angle-wrap traces

1. **Start-grid vector to render pose round-trip:** in `initializeRaceSimulation()` (`src/race/race_step.cpp`), a
   16-byte `CourseVector` start position `(x, y, z) = (2.0, 3.0, -4.0)` converts to Q12 simulation state:
   - `car->position = (int(2 * 4096), -int(-4 * 4096), int(3 * 4096)) = (8192, 16384, 12288)`.
   - In `updateVehicleRenderPose()`, the prior `position[0..2]` first copies into `previousPosition[0..2]`. With
     `centerOffset = 0`, `vehicle->position` evaluates to
     `(8192 / 4096, 12288 / 4096, -(16384 / 4096)) = (2.0, 3.0, -4.0)`, recovering the course coordinates.
   - With `centerOffset = 4096` (1 m) and unit forward axis `axes[0] = (4096, 0, 0)`,
     `x = mulShift<12>(4096, 4096) = 4096`, shifting `vehicle->position[0]` to `(8192 - 4096) / 4096 = 1.0`.
2. **Half-turn angle wrapping (`wrapSignedAngle()`, `src/physics/angle_step.cpp`):** angles wrap into `[-2048, 2047]`, so
   `wrapSignedAngle(2048)` returns `-2048`, and `wrapSignedAngle(-2048)` remains `-2048`.
3. **Roll damping vs roll spring gain (`integrateBodyMotion()`):** with front damper difference `4096`, `pitchGains[0] = 2048`,
   `rollGains[0] = 1024`, and `timeStep = 1092`, roll damping adds `trunc(2048 * 1092 / 65536) = 34` instead of `17`
   ([findings.md](../findings.md)).

Proof: `src/race/race_step.cpp`, `initializeRaceSimulation()`, `stepRaceSimulation()`; `src/physics/suspension_motion.cpp`, `updateVehicleMotionAndOrientation()`, `updateVehicleRenderPose()`; `src/physics/suspension.cpp`, `updateWheelSurfaces()`, `updateWheelSuspensionForce()`, `integrateBodyMotion()`, `correctExcessiveCompression()`; `src/physics/wheel_offsets.cpp`; `src/physics/wheel_magnitude.cpp`; `src/physics/wheel_motion.cpp`; `src/physics/axis_q12.cpp`, `buildOrientationAxesQ12()`; `src/physics/steering_feedback.cpp`, `updateVehicleFeedback()`, `emitTireSmoke()`, `updateVehicleVibration()`; `src/physics/angle_step.cpp`, `wrapSignedAngle()`; `include/race/course.h`, `include/physics/car_state.h`, `include/physics/tire_feedback.h`, `include/physics/car_simulation.h`.
