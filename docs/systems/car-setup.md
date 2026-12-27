# Car setup

Fourteen 448-byte `CarSpec` rows sit at `0x002910c8` as `g_raceCarSpecs` (`src/race/race_step.cpp` via
`include/race/car_specs_data.inc`, 22,656 bytes total with the following 4,096-entry `short` `g_sineTable` and
`g_cosineTable`). Before racing or entering the showroom, `buildCarPhysicsFromSpec()` (`src/physics/car_setup.cpp`)
converts compact datasheet integers into Q12/Q16 runtime parameters inside `CarPhysics` (`include/physics/car_spec.h`,
`include/physics/car_setup.h`, `include/physics/car_physics.h`, `include/physics/fixed_point.h`).

## Two callers and fixed-point representation rules

- **Race startup:** `initializeRaceSimulation()` (`src/race/race_step.cpp`) populates `g_sineTable` and `g_cosineTable`
  once (`sinf`/`cosf` × 4,096), picks spec index `2 * i + variant` for an input-bound car or `2 * i` for AI entries
  (selecting at most `{0, 1, 2, 4, 6, 8, 10}`, see [findings.md](../findings.md)), and calls `initializeRaceVehicle()`
  (`src/physics/vehicle_init.cpp`) -> `buildCarPhysicsFromSpec()`.
- **Showroom startup:** `MenuShowroom::initialize()` calls `buildCarPhysicsForModel(&physics, 0)`
  (`src/physics/model_setup.cpp`), which reads even row `2 * model` (`g_raceCarSpecs[0]`) and invokes
  `buildCarPhysicsFromSpec()` directly without initializing a race.

The simulation uses four distinct numeric scales: Q12 metres / tonnes / kN (`4096 = 1.0`), Q16 course line distance and
time step (`65536 = 1.0`), Q12 full turns (`0x1000 = 360°`, `DEGREES(d)`), and explicit 64-bit wide products
(`mulShiftWide<N>()`, `fixedMulQ12()`) versus 32-bit products (`mulShift<N>()`) in `include/physics/fixed_point.h` and
`src/physics/car_setup.cpp`.

```mermaid
flowchart TD
  S["g_raceCarSpecs + g_sineTable/g_cosineTable (0x002910c8: 14 x 448 B CarSpec + sin/cos tables)"]
  S -->|"initializeRaceSimulation() -> spec 2*i [+variant]"| VI["initializeRaceVehicle() -> buildCarPhysicsFromSpec()"]
  S -->|"MenuShowroom::initialize() -> buildCarPhysicsForModel(0)"| BP["buildCarPhysicsFromSpec()"]
  VI --> BP
  BP --> E["buildEngineCurve() [src/physics/engine_performance.cpp]"]
  BP --> T["buildTransmissionData() -> calculateTireDimensions() + resolveDrivetrainSettings() + calculateGearRatios()"]
  BP --> SUS["initializeAxleSuspension() -> pitchGains (axleDistances), rollGains (halfTracks)"]
  BP --> TR["buildTireSlipGripCurves() / buildTireLoadCamberCurves() -> CurveShort / CurvePair"]
  BP --> ENV["loadEnvironmentSettings() [src/physics/feedback_curve.cpp]"]
```

## Worked tyre-dimension and curve-interpolation traces

1. **Row 0 (`"m2g6n"`) tyre dimensions (`calculateTireDimensions()`, `src/physics/tire_dimensions.cpp`):** row 0 specifies
   `tireWidths = {22, 22}`, `tireAspects = {9, 9}`, and `rimDiameters = {17, 17}`. Axle `0` reads index `0`; any
   nonzero `axle` reads index `1`. Computing in exact truncating integer arithmetic:
   - Tyre section width: `((22 * 10 + 5) << 12) / 1000 = (225 * 4096) / 1000 = 921600 / 1000 = 921` Q12 m (0.22485 m).
   - Sidewall height: `921 * 9 / 20 = 8289 / 20 = 414` Q12 m.
   - Rim radius: `17 * 254 * 4096 / 20000 = 17686528 / 20000 = 884` Q12 m.
   - Total wheel radius: `414 + 884 = 1298` Q12 m (0.31689 m).
2. **Piecewise-linear table lookup (`interpolateCurve()`, `src/physics/curve_short.cpp`):** given a two-point `CurveShort`
   with `x = {0, 4}` and `y = {10, 1}`:
   - `value = -1 <= x[0]`: clamps immediately and returns `y[0] = 10`.
   - `value = 2`: lies in `[0, 4]`, returning `10 + trunc((2 - 0) * (1 - 10) / (4 - 0)) = 10 + trunc(-18 / 4) = 10 - 4 = 6`.
   - `value = 4 >= x[last]`: clamps immediately and returns `y[last] = 1`.

`src/physics/curve_pair.cpp` (`interpolateCurvePair()`) evaluates paired longitudinal/lateral grip tables simultaneously
using the same clamping and truncating division; `src/physics/curve_table.cpp` (`interpolateIntCurve()`) provides the
32-bit variant used for rolling resistance and aerodynamic curves.

Proof: `src/physics/model_setup.cpp`, `buildCarPhysicsForModel()`; `src/physics/car_setup.cpp`, `buildCarPhysicsFromSpec()`, `buildTireSlipGripCurves()`, `buildTireLoadCamberCurves()`; `src/physics/engine_performance.cpp`, `buildEngineCurve()`; `src/physics/transmission.cpp`, `buildTransmissionData()`; `src/physics/gear_ratios.cpp`, `calculateGearRatios()`; `src/physics/tire_dimensions.cpp`, `calculateTireDimensions()`, `resolveDrivetrainSettings()`; `src/physics/vehicle_init.cpp`, `initializeRaceVehicle()`; `src/physics/curve_short.cpp`, `interpolateCurve()`; `src/physics/curve_pair.cpp`, `interpolateCurvePair()`; `src/physics/curve_table.cpp`, `interpolateIntCurve()`; `src/physics/feedback_curve.cpp`, `loadEnvironmentSettings()`; `include/physics/car_spec.h`, `include/physics/car_setup.h`, `include/physics/car_physics.h`, `include/physics/fixed_point.h`, `include/physics/environment.h`; `src/race/race_step.cpp`, `include/race/car_specs_data.inc`.
