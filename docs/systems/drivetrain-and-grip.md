# Drivetrain and grip

Each vehicle's longitudinal and yaw dynamics execute inside `updateVehicleControlsAndForces()`
(`src/physics/suspension_motion.cpp`), operating at `0x1000` (4,096) full control demand, `KMH = 1138` Q12 m/s, and
nominal `timeStep = FRAME_TIME = 1092` Q16 s. The pipeline cleanly separates aerodynamic/grip preparation, driver input
or AI control, wheel-slip evaluation, drivetrain torque routing, and body velocity integration across
`src/physics/tire_response.cpp`, `src/physics/aero.cpp`, `src/physics/engine_limits.cpp`, `src/physics/differential.cpp`,
`src/physics/drivetrain.cpp`, `src/ai/gear_shift.cpp`, `src/ai/steering_assist.cpp`, `src/physics/wheel_slip.cpp`,
`src/physics/wheel_contact_gain.cpp`, `src/physics/wheel_direction.cpp`, and `src/ai/ai_driver.cpp`.

## Per-step force and drivetrain pipeline

```mermaid
flowchart TD
  P["prepareVehicleStep(): updateVehicleTimeStep() -> engine torque/drag -> aero drag/downforce -> wheel contact grip"] --> CTRL["updateVehicleControls(): player RaceInput::read() or updateAiDriver()"]
  CTRL --> F["updateVehicleForces(): wheel steer directions -> longitudinal slip -> steering/traction aids"]
  F --> DT["updateDrivetrainAndTireForces()"]
  DT --> T1["prepareWheelDrives() -> updateRollingResistance() -> evaluateTireSlipCurves()"]
  T1 --> T2["computeLongitudinalTireForces() -> computeLateralForces() -> integrateLongitudinalMotion()"]
  T2 --> T3["computeWheelReactionForces() -> applySteeringBiasedLsdTorque() -> updateAxleDriveTorques() -> updateWheelDifferentials()"]
  T3 --> T4["updateEngineSpeed() -> applyNextGear() -> updateYawAndLateralAcceleration() -> integrateBodyVelocity()"]
  T4 --> MD["computeMotionDelta() [feeds updateCarCollisions()]"]
```

- **Grip vs longitudinal brake projection:** `evaluateTireSlipCurves()`, `computeLongitudinalTireForces()`, and
  `computeLateralForces()` produce independent per-wheel `drivingForce`, `brakingForce`, and `lateralForce` values.
  During `integrateLongitudinalMotion()`, however, the nonzero-speed braking loop subtracts
  `mulShift<12>(drives[i].sine, wheels[0].lateralForce)` for all four wheels `i = 0..3` instead of indexing
  `wheels[i].lateralForce` ([findings.md](../findings.md)). `updateYawAndLateralAcceleration()` separately reads each
  wheel's own `wheels[i].lateralForce` when summing lateral force and yaw moment (clamping `yawVelocity` to
  `±MAXIMUM_YAW_VELOCITY = ±(1 << 19)`).
- **Standstill clamp (`integrateBodyVelocity()`):** when grounded, speed lies within `(-KMH, +KMH)`, all four wheels
  have zero `slipStrength`, and any wheel carries `WHEEL_BRAKING`, the integrator zeroes horizontal velocity, yaw rate,
  drive force, and accelerations so the car holds stationary under braking.
- **Differentials (`src/physics/differential.cpp`):** routes engine output across `DRIVE_FRONT`, `DRIVE_REAR`,
  `DRIVE_ALL`, viscous, clutch, controlled, and locking centre/axle differentials (`0x7fffffff` sentinel for locked
  coupling).

## Worked rev-limiter and gear-selection boundary traces

1. **Rev-limiter hysteresis (`computeThrottleOutput()`, `src/physics/engine_limits.cpp`):** suppose
   `engine->maximumRpm = 7700`, `engineTorque = 100`, `engineDrag = 20`, `throttle = 4096`, and `revLimiterActive = 0`:
   - At `rpm = 7700` (`>= maximumRpm`): `revLimiterActive` latches to `1`, `output` stays `0`, and the function returns
     `0 - 20 = -20` (engine braking only).
   - At `rpm = 7200` (`7200 < 7700 - 500` is `7200 < 7200`, false): `revLimiterActive` stays `1`, still returning `-20`.
   - At `rpm = 7199` (`7199 < 7200`, true): `revLimiterActive` clears to `0`, `output = (4096 * (100 + 20)) >> 12 = 120`,
     and the function returns `120 - 20 = 100`.
2. **Speed-based gear selection (`selectGearForSpeed()`, `src/ai/gear_shift.cpp`):**
   - Negative speed (`speed < 0`) returns `0` (reverse) **before** checking `gears->gearCount`.
   - Nonnegative speed (`speed >= 0`) with `gears->gearCount < 3` returns `1` directly.
   - For 3 or more gears, the loop scans `i = 1..gearCount-1` against
     `limit = ((long)RPM(redlineRpm - 500) << 12) / wheelRatios[i]`, returning the first `i` where `speed < limit` or
     `gearCount` at the top end.

Proof: `src/physics/tire_response.cpp`; `src/physics/aero.cpp`; `src/physics/engine_limits.cpp`, `computeThrottleOutput()`, `computeEngineOutput()`; `src/physics/differential.cpp`; `src/physics/drivetrain.cpp`, `updateDrivetrainAndTireForces()`, `computeLateralForces()`, `integrateLongitudinalMotion()`, `updateYawAndLateralAcceleration()`, `integrateBodyVelocity()`; `src/ai/gear_shift.cpp`, `selectGearForSpeed()`, `determineNextGear()`; `src/ai/steering_assist.cpp`; `src/physics/wheel_slip.cpp`; `src/physics/wheel_contact_gain.cpp`; `src/physics/wheel_direction.cpp`; `src/ai/ai_driver.cpp`; `include/physics/car_state.h`, `include/physics/car_simulation.h`, `include/physics/car_physics.h`, `include/physics/fixed_point.h`.
