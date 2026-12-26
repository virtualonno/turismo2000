# Car setup

Fourteen 448-byte `CarSpec` rows sit at `0x002910c8` inside `g_carSpecsAndAngleTables` (`src/data/engine_sound.c`,
22,656 bytes total: `14 × 448 = 6,272` bytes of specs followed by 4,096-entry `short` `g_sineTable` and
`g_cosineTable`). Before racing or entering the showroom, `buildCarPhysicsFromSpec()` (`src/boot/car_setup.cpp`)
converts compact datasheet integers into Q12/Q16 runtime parameters inside `CarPhysics` (`include/car_spec.h`,
`include/car_setup.h`, `include/car_physics.h`, `include/fixed_point.h`).

## Two callers and fixed-point representation rules

- **Race startup:** `initializeRaceSimulation()` (`src/boot/race_step.cpp`) populates `g_sineTable` and `g_cosineTable`
  once (`sinf`/`cosf` × 4,096), picks spec index `2 * i + variant` for an input-bound car or `2 * i` for AI entries
  (selecting at most `{0, 1, 2, 4, 6, 8, 10}`, see [findings.md](../findings.md)), and calls `initializeRaceVehicle()`
  (`src/boot/vehicle_init.cpp`) -> `buildCarPhysicsFromSpec()`.
- **Showroom startup:** `MenuShowroom::initialize()` calls `buildCarPhysicsForModel(&physics, 0)`
  (`src/boot/model_setup.cpp`), which reads even row `2 * model` (`g_raceCarSpecs[0]`) and invokes
  `buildCarPhysicsFromSpec()` directly without initializing a race.

The simulation uses four distinct numeric scales: Q12 metres / tonnes / kN (`4096 = 1.0`), Q16 course line distance and
time step (`65536 = 1.0`), Q12 full turns (`0x1000 = 360°`, `DEGREES(d)`), and explicit 64-bit wide products
(`mulShiftWide<N>()`, `fixedMulQ12()`) versus 32-bit products (`mulShift<N>()`) in `include/fixed_point.h` and
`src/boot/car_setup.cpp`.

```mermaid
flowchart TD
  S["g_carSpecsAndAngleTables (0x002910c8: 14 x 448 B CarSpec + sin/cos tables)"]
  S -->|"initializeRaceSimulation() -> spec 2*i [+variant]"| VI["initializeRaceVehicle() -> buildCarPhysicsFromSpec()"]
  S -->|"MenuShowroom::initialize() -> buildCarPhysicsForModel(0)"| BP["buildCarPhysicsFromSpec()"]
  VI --> BP
  BP --> E["buildEngineCurve() [src/boot/engine_performance.cpp]"]
  BP --> T["buildTransmissionData() -> calculateTireDimensions() + resolveDrivetrainSettings() + buildGearRatios()"]
  BP --> SUS["initializeAxleSuspension() -> pitchGains (axleDistances), rollGains (halfTracks)"]
  BP --> TR["buildTireSlipGripCurve() / buildTireLoadCamberCurve() -> CurveShort / CurvePair"]
  BP --> ENV["loadEnvironmentSettings() [src/boot/feedback_curve.cpp]"]
```

## Worked tyre-dimension and curve-interpolation traces

1. **Row 0 (`"m2g6n"`) tyre dimensions (`calculateTireDimensions()`, `src/boot/tire_dimensions.cpp`):** row 0 specifies
   `tireWidths = {22, 22}`, `tireAspects = {9, 9}`, and `rimDiameters = {17, 17}`. Axle `0` reads index `0`; any
   nonzero `axle` reads index `1`. Computing in exact truncating integer arithmetic:
   - Tyre section width: `((22 * 10 + 5) << 12) / 1000 = (225 * 4096) / 1000 = 921600 / 1000 = 921` Q12 m (0.22485 m).
   - Sidewall height: `921 * 9 / 20 = 8289 / 20 = 414` Q12 m.
   - Rim radius: `17 * 254 * 4096 / 20000 = 17686528 / 20000 = 884` Q12 m.
   - Total wheel radius: `414 + 884 = 1298` Q12 m (0.31689 m).
2. **Piecewise-linear table lookup (`interpolateCurve()`, `src/boot/curve_short.cpp`):** given a two-point `CurveShort`
   with `x = {0, 4}` and `y = {10, 1}`:
   - `value = -1 <= x[0]`: clamps immediately and returns `y[0] = 10`.
   - `value = 2`: lies in `[0, 4]`, returning `10 + trunc((2 - 0) * (1 - 10) / (4 - 0)) = 10 + trunc(-18 / 4) = 10 - 4 = 6`.
   - `value = 4 >= x[last]`: clamps immediately and returns `y[last] = 1`.

`src/boot/curve_pair.cpp` (`interpolateCurvePair()`) evaluates paired longitudinal/lateral grip tables simultaneously
using the same clamping and truncating division; `src/boot/curve_table.cpp` (`interpolateIntCurve()`) provides the
32-bit variant used for rolling resistance and aerodynamic curves.

Proof: `src/boot/model_setup.cpp`, `buildCarPhysicsForModel()`; `src/boot/car_setup.cpp`, `buildCarPhysicsFromSpec()`; `src/boot/engine_performance.cpp`, `buildEngineCurve()`; `src/boot/transmission.cpp`, `buildTransmissionData()`; `src/boot/gear_ratios.cpp`; `src/boot/tire_dimensions.cpp`, `calculateTireDimensions()`, `resolveDrivetrainSettings()`; `src/boot/vehicle_init.cpp`, `initializeRaceVehicle()`; `src/boot/curve_short.cpp`, `interpolateCurve()`; `src/boot/curve_pair.cpp`, `interpolateCurvePair()`; `src/boot/curve_table.cpp`, `interpolateIntCurve()`; `src/boot/feedback_curve.cpp`, `loadEnvironmentSettings()`; `include/car_spec.h`, `include/car_setup.h`, `include/car_physics.h`, `include/fixed_point.h`, `include/environment.h`; `src/data/engine_sound.c`.
