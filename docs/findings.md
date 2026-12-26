# Preservation findings

Code reads of `PAPX_902.03` (Gran Turismo 2000, PlayStation Festival 2000 Taikenban, 737,888 bytes, SHA-256
`c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949`) establish the shipped mechanisms, arithmetic
defects, dormant hooks, hidden controls, and toolchain facts below.

## Scope and observation classes

Every finding in this document comes from reading the matched Emotion Engine source of this single executable.
Numerical inputs are worked boundary tests traced through the matched instructions and expressions, not console
recordings. No console capture, disc-image file inventory, or comparison with a second `PAPX_902.03` pressing was
performed. One comparative finding cites corresponding code in the PlayStation release of *Gran Turismo 2* explicitly
and separately from `PAPX_902.03`.

No inference about a development cut or author intent follows from unused capacity, an empty hook, or a missing direct
call site. No global dead-code count is defensible from direct call graphs alone: indirect calls, virtual tables,
startup constructor arrays, interrupt registrations, thread entry pointers, and data-table callbacks reach routines that
have no direct call instruction in `.text`. For example, `drawRacePosition()` passes rows of `g_positionPixels`
(`src/hud/race_hud.cpp`, 64 × 256 × 4 = 65,536 bytes) directly to DMA uploads, and `main()` calls `runTopMenu()` and
`playRaceMusic()`.

Proof: `src/app/main.cpp`, `main()`, `runTopMenu()`, `playRaceMusic()`; `src/hud/race_hud.cpp`, `drawRacePosition()`, `g_positionPixels`.

## Startup, memory, and runtime

### Startup clears 28 bytes past the linked end symbol

The `.sbss`/`.bss` clearing loop in `_start` stores a 16-byte quadword (`sq $0, ($2)`) before testing `sltu $1, $2, $3`
against `_end` (`0x006f0e54`) and advancing `$2` by 16 in the branch delay slot. Starting from `_fbss = 0x002b2f80`, the
store at `0x006f0e50` passes `0x006f0e50 < 0x006f0e54`, so the loop executes one further iteration at `0x006f0e60`,
writing zero through `0x006f0e6f` before `0x006f0e60 < 0x006f0e54` evaluates false. The end-exclusive clear span extends
`0x006f0e70 - 0x006f0e54 = 0x1c` (28 bytes) past `_end`. Kernel heap setup (`SetupHeap` with `_end` and `_heap_size`)
runs immediately afterward; no live allocation exists during that clear.

Proof: `src/app/crt0.S`, `_start`; `docs/program-map.md`.

### The allocator issues `ei` only when the saved interrupt bit was clear

`disableInterrupts()` calls `eeDisableInterruptsSave()`, which reads CP0 Status (`$12`), loops `di; sync.p; mfc0` until
bit `0x10000` (EIE) reads zero, and returns the saved masked bit (`0x10000` if interrupts were enabled, `0` if disabled).
`restoreInterrupts()` tests `if (!enabled)` before calling `eeEnableInterruptsBarrier()` (`ei`). Entering
`Allocator::allocate()` or `Allocator::free()` with interrupts enabled therefore exits without re-enabling them;
entering with interrupts already disabled executes `ei` on exit. Failed allocation searches take the same exit path.
This proves the local instruction contract of the allocator critical section, not that the whole program runs with
interrupts disabled.

Proof: `src/system/allocator.cpp`, `disableInterrupts()`, `restoreInterrupts()`, `Allocator::allocate()`, `Allocator::free()`; `include/system/ee_cpu.h`, `eeDisableInterruptsSave()`, `eeEnableInterruptsBarrier()`; `src/race/entry_factory.cpp`, `RaceBase::operator new`, `RaceBase::operator delete`.

### The race heap receives at most half the allocation made for it

`initializeCarData()` allocates `0x8000` bytes (32,768 bytes) with `malloc()`, then calls `addRaceHeapMemory()` with
size `0x4000` (16,384 bytes). `Allocator::setMemory()` rounds the base address up to a 16-byte boundary, subtracts that
alignment displacement from `size`, and masks `size` down to a multiple of 16 bytes (`size &= ~15`). A 16-byte-aligned
pointer exposes 16,384 bytes (including block headers); a 1-byte misalignment exposes `(16384 - 15) & ~15 = 16368` bytes.
This establishes the exposed heap span without speculating on why `0x8000` bytes were requested.

Proof: `src/app/main.cpp`, `initializeCarData()`; `src/race/entry_factory.cpp`, `addRaceHeapMemory()`; `src/system/allocator.cpp`, `Allocator::setMemory()`.

### The IOP progress message prints an empty module name

In `loadIopModule()`, the uppercase copy loop advances the `name` parameter itself until `*name == 0` while building
`cdrom0:\<NAME>;1` in `path`. For `"padman.irx"`, `sceSifLoadModule()` receives `"cdrom0:\PADMAN.IRX;1"`, while the
preceding `printf("Loading IOP module `%s' ... ", name)` receives the terminating NUL byte of `name` and prints
`Loading IOP module `' ... `. On a negative return value, the error branch prints `path` (`"Can't load module %s.\n"`)
and calls `exit(0)`.

Proof: `src/app/main.cpp`, `initializeIop()`, `loadIopModule()`.

### The buffer formatter stops at the format terminator without appending one

`formatToTarget()` loops over `format` and breaks as soon as `*format == 0`, without calling `target->put(0)`.
`PrintTarget::put()` stores only supplied characters into the caller's buffer. Calling `sprintf()` with format `"AB"`
into a 3-byte buffer holding `"xyz"` returns 2 and leaves `"ABz"` with no NUL terminator. `drawSpeed()` zeroes all 64
bytes of its stack buffer before calling `sprintf()`, and `drawTimeLimit()` zeroes its first five bytes; MPEG error
diagnostics in `_Error1()` pass an uninitialized 256-byte stack buffer to `sprintf()`, so trailing bytes after the
formatted text depend on prior stack contents.

Proof: `src/system/sprintf.cpp`, `sprintf()`; `src/system/vsprintf.cpp`, `vsprintf()`, `PrintTarget::put()`; `src/system/print_format.cpp`, `formatToTarget()`; `src/hud/race_hud.cpp`, `drawSpeed()`, `drawTimeLimit()`; `src/sdk/libmpeg/mpeg_sequence.c`, `_Error1()`.

### The `%F` widening test includes two fraction bits

In `formatToTarget()`, the `%F` specifier consumes an 8-byte argument slot as a 32-bit `int`, shifts the bits left by
29 (`dsll`), selects a bias of `0x380` (positive) or `0xc80` (negative) shifted left by 52 (`dsll32` by 20), adds the
bias (`daddu`), and conditionally keeps the sum using `lui 0x7fe0` (`0x7fe00000`, bits 21–30) as the zero-test mask
instead of the IEEE-754 single-precision exponent mask `0x7f800000` (bits 23–30). Positive subnormal `0x001fffff` masks
to zero and produces `0.0`. Positive subnormal `0x00200000` (exact value $2^{-128}$) passes the mask, shifts to
`0x0004000000000000`, and adds `0x3800000000000000`, yielding double bits `0x3804000000000000` ($1.25 \times 2^{-127}$)
before decimal conversion.

Proof: `src/system/print_format.cpp`, `formatToTarget()`, `GET_ARG`.

### The matched `%F` block fixes an instruction order, not original authorship

The 12 instructions of the `%F` widening block occupy `[0x00247278, 0x002472a8)` (`0x30 / 4 = 12` instructions).
`dsll` by 29 precedes `lui 0x7fe0`, and both exponent biases build with `li` followed by `dsll32` by 20; the
reconstruction uses five early-clobber register operands without hardcoded register names. Prior scheduling experiments
documented in [assembly.md](assembly.md) tested all 69,816 dependency-respecting instruction orders and obtained 14
distinct compiler schedules, all placing the `0x7fe0` load before `dsll`. Those trials were recorded previously rather
than rerun here; they justify keeping an inline assembly block to reproduce the schedule, without proving the original
source language of that block.

Proof: `src/system/print_format.cpp`, `formatToTarget()`; `docs/assembly.md`.

### An empty constructor has a startup table entry

`constructMenuNothing()` (`src/menu/menu_stub.cpp`, `0x00212f78`) has an empty body, yet the linker-synthesized
`collect2` tables (declared under `config/gt2000/`) list both its constructor pointer
(`constructMenuNothing__Fv`) and its `.eh_frame` entry (`_GLOBAL_$F$constructMenuNothing__Fv`). Its address is therefore
taken at link time and executed by static constructor dispatch even though no source function calls it directly.
Similarly, `CourseScene` includes a fifth mesh slot (`extra`) that `relocateCourseScene()` relocates and
`drawCourseExtraMesh()` renders; `drawCourseScene()` and `RacePS2Festival::draw()` call only sky, background, course,
and environment draws rather than `drawCourseExtraMesh()`.

Proof: `src/menu/menu_stub.cpp`, `constructMenuNothing()`; `src/graphics/model_submit.cpp`, `relocateCourseScene()`, `drawCourseScene()`, `drawCourseExtraMesh()`.

## Menu, showroom, and presentation

### Script opcode 16 scales the colour step by 3,600 relative to a linear 60-step fade

`ScriptTrack::fadeToColor()` (opcode 16, `MENU_SCRIPT_FADE_TO_COLOR`) initializes its countdown to
`int(command->values[4] * 60.0f)` frames, but computes each per-frame delta as
`(target - current) / command->values[4] * 60.0f` rather than `(target - current) / (command->values[4] * 60.0f)`. For a
1-second fade from 0.0 to 0.5, the per-frame step is `0.5 / 1.0 * 60.0 = 30.0` instead of `1 / 120` (`0.008333...`).
`ADD_CLAMPED` saturates corner 0 to `1.0` on the first frame, corners 1–3 copy corner 0, and on the 61st invocation
`--frames < 0` snaps all four corners to `0.5` and advances `index`. A zero duration (`values[4] == 0.0f`) skips the
division and writes the endpoint immediately. `fadeToColor()` occupies slot 16 of `kMenuScriptHandlers`, while the
menu's named fade-in and fade-out scripts (`kMenuFadeInScript`, `kMenuFadeOutScript`) instead use
`MENU_SCRIPT_STEP_COLOR` (`ScriptTrack::stepColor()`).

Proof: `src/menu/menu_script.cpp`, `ScriptTrack::run()`, `ScriptTrack::fadeToColor()`, `ScriptTrack::stepColor()`, `kMenuScriptHandlers`; `include/menu/menu_drawable.h`, `ADD_CLAMPED`; `include/menu/menu_script.h`, `MenuScriptOpcode`; `src/menu/taiken_sequence.cpp`, `kMenuFadeInScript`, `kMenuFadeOutScript`, `createMenuFadeIn()`, `createMenuFadeOut()`.

### Showroom toe and camber undergo a second angle conversion

Car setup stores toe and camber in Q12 turns (4,096 units = 360 degrees). `MenuShowroom::drawCar()` multiplies each
angle by `6.283185307f / 4096.0f`, converting Q12 turns to radians, and passes the result to `pgluRotateY()` and
`pgluRotateZ()`, both of which expect degrees and invoke `pgluSinCosDegrees()`, multiplying again by $\pi / 180$ (`0.017453292f`). For a test toe of 64 Q12 units (5.625 degrees), the first product is
`0.09817477` radians, which `pgluRotateY()` treats as 0.098175 degrees (scaled down by $\pi / 180$). Even wheels negate
toe; odd wheels add `180.0f` after the first conversion, so the 180-degree wheel reversal retains full degree scale.
Camber undergoes the same double conversion without the 180-degree offset.

Proof: `src/physics/car_setup.cpp`, `buildCarPhysicsFromSpec()`; `src/menu/showroom.cpp`, `MenuShowroom::drawCar()`; `src/graphics/pgl/pglu_vu0.S`, `pgluRotateY()`, `pgluRotateZ()`, `pgluSinCosDegrees()`.

### Holding Select changes the showroom pass count and shoulder buttons light the brakes

Every menu frame, `TaikenSequence::update()` sets `g_menuShowroom.antialias` to `0` while `BUTTON_SELECT` is held and
`1` otherwise, and sets `g_menuShowroom.brakeLights` to `1` when any bit in `SHOULDER_BUTTONS` (`BUTTON_L1 | BUTTON_L2 |
BUTTON_R1 | BUTTON_R2`, mask `0x000f`) is held. In `MenuShowroom::draw()`, when `blended` is nonzero and `mirrored` is
zero, `antialias != 0` allocates an offscreen `firstPass` surface and executes two `drawCar()` passes with half-weight
accumulation (`0.5f`) and `pglOffsetY(0.25f)` on the second pass; setting `antialias` to `0` takes the single-draw
branch. Mirrored draws never enter the two-pass branch. `MenuShowroom::draw()` maps `brakeLights != 0` to
`CarModel::Lit` and `0` to `CarModel::Dark`.

Proof: `src/menu/taiken_sequence.cpp`, `TaikenSequence::update()`; `include/menu/taiken_sequence.h`, `TaikenSequence::getHeldButtons()`; `src/menu/menu_model.cpp`, `Model::draw()`; `src/menu/showroom.cpp`, `MenuShowroom::draw()`.

## Race rules, physics, and cameras

### The exact L2 + Select chord stops the race update without entering pause

At the top of `RacePS2Festival::update()`, immediately after the `finished` check, the code tests
`input->getHeldButtons() == (BUTTON_L2 | BUTTON_SELECT)` (`0x0001 | 0x0100 = 0x0101`), an exact equality rather than a
bitmask test. When true, the method returns before ticking the race clock, stepping the simulation, updating cameras,
updating car sounds, checking pause input, or stepping `updateParticleField()`. Holding Cross simultaneously yields
`0x0141`, failing the equality and resuming normal updates. Because `runFrameThread()` continues running outside
`update()`, controller polling, sequencer and voice updates, and `RacePS2Festival::draw()` remain active.

Proof: `include/system/control.h`, `BUTTON_L2`, `BUTTON_SELECT`, `BUTTON_CROSS`; `src/system/control.cpp`, `Control::getHeldButtons()`; `src/race/race_festival.cpp`, `RacePS2Festival::update()`; `src/app/game_object.cpp`, `runFrameThread()`.

### The six-entry start path selects at most seven of fourteen specification rows

`g_raceCarSpecs` (`src/race/race_step.cpp`, starting at `0x002910c8`) holds 14 `CarSpec` rows of 448 bytes
each (6,272 bytes) ahead of `g_sineTable` and `g_cosineTable`; rows 12 and 13 carry code string `"-null"`.
`createRaceContext()` creates six `RaceEntryCar` entries with `input = 0`, and `RacePS2Festival::start()` binds player
input only to entry 0 outside `RACE_DEMO`. In `initializeRaceSimulation()`, AI entries select spec index `2 * i` and an
input-bound entry selects `2 * i + variant`, where `main()` normalizes `variant` to `0` or `1`. The reachable spec
indices across player, replay, and demo starts are therefore `{0, 1, 2, 4, 6, 8, 10}`. `MenuShowroom::initialize()`
calls `buildCarPhysicsForModel(&physics, 0)`, which reads row 0 (`2 * 0`). Rows 3, 5, 7, 9, and 11 share the code
strings of the preceding even rows, establishing a selection bound of seven rows rather than seven distinct unshown
vehicles.

Proof: `src/race/race_step.cpp`, `g_raceCarSpecs`, `g_sineTable`, `initializeRaceSimulation()`; `src/race/entry_factory.cpp`, `createRaceContext()`; `src/race/race_entry.cpp`, `RaceEntryCar::RaceEntryCar()`; `src/race/race_festival.cpp`, `RacePS2Festival::start()`; `src/app/main.cpp`, `main()`; `src/menu/showroom.cpp`, `MenuShowroom::initialize()`; `src/physics/model_setup.cpp`, `buildCarPhysicsForModel()`.

### The frame clock, not the two-lap helper, supplies the festival timeout

`createRaceContext()` initializes `context->timeLimit` to `2 * 60 * FRAME_RATE = 7200` frames (120 seconds at 60 Hz).
`RacePS2Festival::update()` finishes a race when `isRaceInputRecordingDone()` triggers (player or replay) or when
`RaceContext::isTimeUp()` returns nonzero (`timeLimit && timeRemaining <= 0`). Separately, `hasCarFinished()` in
`src/ai/ai_line_control.cpp` checks a fixed `lapLimit()` of 2 (incremented to 3 when `linePosition` is in the first
half of the lap) and a `timeLimited` timeout against `2 * 60 * 60 * CLOCK_SECOND = 21600000` clock units (two hours).
Neither expression governs the festival countdown; player input recording capacity is `RECORDING_LENGTH = 7260` frames
(121 seconds), one second longer than the default frame clock.

Proof: `src/race/entry_factory.cpp`, `createRaceContext()`; `src/race/entry_list.cpp`, `RaceContext::isTimeUp()`; `src/race/race_festival.cpp`, `RacePS2Festival::update()`; `src/ai/ai_line_control.cpp`, `lapLimit()`, `hasCarFinished()`; `src/race/race_input.cpp`, `RECORDING_LENGTH`.

### The roll spring uses track-based gains while roll damping uses axle-based gains

In `integrateBodyMotion()`, roll angular acceleration sums `(springForces[0] - springForces[1]) * rollGains[0]` and
`(springForces[2] - springForces[3]) * rollGains[1]`, where `buildCarPhysicsFromSpec()` derives `rollGains` from
`halfTracks`. The immediately following roll-damping update instead multiplies `(damperForces[0] - damperForces[1])` by
`pitchGains[0]` and `(damperForces[2] - damperForces[3])` by `pitchGains[1]`, which derive from longitudinal
`axleDistances`. Each force-gain product truncates toward zero via `mulShift<12>()`, and the axle sum multiplies
`vehicle->timeStep` via `mulShift<16>()`. With a front damper difference of 4,096, `pitchGains[0] = 2048`,
`rollGains[0] = 1024`, and `timeStep = FRAME_TIME = 1092`, the damping increment is `trunc((2048 * 1092) / 65536) = 34`
instead of `17`. A strict sign reversal zeroes `rollVelocity`; otherwise it clamps to `[-16384, 16383]` and `roll`
clamps to `±512` (`±DEGREES(45)`), zeroing `rollVelocity` on clamp.

Proof: `src/physics/suspension.cpp`, `integrateBodyMotion()`; `src/physics/car_setup.cpp`, `buildCarPhysicsFromSpec()`; `include/physics/fixed_point.h`, `mulShift()`, `DEGREES`; `include/physics/car_physics.h`, `FRAME_TIME`.

### All four longitudinal brake projections read wheel zero's lateral force

After `computeLateralForces()` populates `wheels[0..3].lateralForce`, the nonzero-speed braking loop in
`integrateLongitudinalMotion()` accumulates `mulShift<12>(drives[i].cosine, wheels[i].brakingForce)` for each wheel
`i`, but subtracts `mulShift<12>(drives[i].sine, wheels[0].lateralForce)` on every iteration instead of indexing
`wheels[i]`. With `drives[1].sine = 2048`, all other sines and all braking forces zero, `wheels[0].lateralForce = 800`,
and `wheels[1].lateralForce = 200`, the braking sum is `-(2048 * 800 / 4096) = -400` rather than `-100`. The loop
reuses `wheels[0].lateralForce` as an operand without overwriting `wheels[1..3]`.

Proof: `src/physics/drivetrain.cpp`, `updateDrivetrainAndTireForces()`, `computeLateralForces()`, `integrateLongitudinalMotion()`.

### Swapping two cars across the start line need not negate their gap

In `getCarProgressDifference()`, `lap = getAdjustedLap(a) - getAdjustedLap(b)` and
`gap = a->linePosition - b->linePosition`. Both opposite-sign wrap adjustments add `getCourseLengthFixed(race)`: the
`lap > 0 && gap < 0` branch decrements `lap` and adds length, and the `lap < 0 && gap > 0` branch increments `lap` and
also adds length instead of subtracting it. Writing distances in metres (stored as Q16, `× 65536`) on a 1,000 m course
with car A on lap 1 at 990 m and car B on lap 2 at 10 m:

- `A - B` starts at `(-1, +980)` and returns `(0, +1980)`.
- `B - A` starts at `(+1, -980)` and returns `(0, +20)`.

Because `adjustTimeScaleForGap()` sets `trailing = (distance > 0)` when `laps == 0`, both orderings classify the second
car as trailing. Race ranking in `compareCarProgress()` compares adjusted laps before `linePosition`, so ordering is
unaffected by this sign error.

Proof: `src/race/race_order.cpp`, `getAdjustedLap()`, `getCarProgressDifference()`, `compareCarProgress()`; `src/race/race_step.cpp`, `getCourseLengthFixed()`, `stepRaceSimulation()`; `src/race/race_gaps.cpp`, `adjustTimeScaleForGap()`.

### Inserting an earlier sector time shifts times but not car identities

When `recordSectorCrossing()` inserts an earlier timestamp into the same-lap sector array, it shifts
`race->sectorTimes[sector][i] = race->sectorTimes[sector][i - 1]` downward from `sectorCounts[sector]` to `place`, then
writes `sectorTimes[sector][place] = time` and `sectorCars[sector][place] = index` without shifting
`race->sectorCars[sector]`. Starting from one unprocessed entry `(car 2, 1010 ms)` at index 0 and inserting
`(car 3, 1005 ms)` yields `sectorTimes = [1005, 1010]` with `sectorCars[0] = 3`, while `sectorCars[1]` retains its
prior unshifted byte rather than receiving `2`. Equal timestamps break the backward scan (`time >= sectorTimes[j - 1]`)
and append at the end. On-screen race positions are maintained separately by `updateRacePositions()`.

Proof: `src/race/race_timing.cpp`, `recordSectorCrossing()`, `processLapAndSplitCrossings()`; `include/race/race_simulation.h`, `RaceSimulation`; `src/race/race_order.cpp`, `updateRacePositions()`.

### The class-one impact penalty cannot fire through the demo's mode query

In `updateCarCollisions()`, a nonzero `impactStrength` clamps at 4,096 and sets `car->penaltyFlags = 1` only when
`getCarModeRuleClass(car) == 1`, `car->penaltyFlags == 0`, and `car->impactStrength > 4096 / 6` (682). Because
`getCarModeRuleClass()` in `src/race/vehicle_stubs.cpp` returns `0` unconditionally, even `impactStrength = 683` with
clear `penaltyFlags` cannot trigger this write. The subsequent independent test still promotes `impactTimer < 36`
(`FRAME_RATE * 3 / 5`) to `60` (`FRAME_RATE`). This rules out that penalty branch, not every possible writer of
`penaltyFlags`.

Proof: `src/physics/collision_step.cpp`, `updateCarCollisions()`; `src/race/vehicle_stubs.cpp`, `getCarModeRuleClass()`; `include/physics/car_physics.h`, `FRAME_RATE`.

### The pit lift has a five-second curve while body integration calls a constant-zero hook

`evaluatePitLift()` models a 5-second (`300`-frame) pit jack curve at 1,228 Q12 units (0.30 m): frames `0–29` return
`0` (`PIT_LIFT_DOWN`), frames `30–269` return `1228` (`PIT_LIFT_UP`), and frames `270` onward (`PIT_LIFT_LOWERING`)
evaluate `(300 - frames) * 1228 / 30` with no lower clamp (frame 285 gives `614`, frame 300 gives `0`, frame 301 gives
`-40`). `integrateBodyMotion()` checks `car->drivingMode == AI_MODE_STOPPED || applyPitLift(vehicle, car)`, and
`applyPitLift()` unconditionally returns `0`. The pit lift curve is therefore not reachable across that call edge.

Proof: `src/physics/suspension.cpp`, `evaluatePitLift()`, `applyPitLift()`, `integrateBodyMotion()`; `include/physics/car_physics.h`, `FRAME_RATE`.

### Both pit slots bypass relocation even when line data needs conversion

When `lines->version > 0`, `initializeEnemyLines()` negates `lines->version` once to mark conversion and walks all
seven slots in `g_courseLineInitializationOrder`. For non-pit slots, it adds `(char *)base` to the stored byte offset,
negates each point's `x` and `y`, and adds `2048` (180 degrees) to `heading`. Before relocation or the point loop,
`if (type == LINE_PIT_IN || type == LINE_PIT_STOP) continue;` skips both pit slots completely, even though the body
below contains `LINE_PIT_STOP` surface and distance logic. A version-1 block therefore flips to `-1` with untouched pit
slots. In the same routine, local `int debug = 0;` is never reassigned, so the `debug == 2` trace branches never print.
This proves the EE initialization behaviour without making any claim about pit data present in `oldcourse/seattle.ene`.

Proof: `src/ai/enemy_line.cpp`, `initializeEnemyLines()`; `include/ai/enemy_lines.h`, `EnemyLines`, `LINE_PIT_IN`, `LINE_PIT_STOP`.

### Split and lap hooks return without logging while timing still advances

`processLapAndSplitCrossings()` records each sector crossing and then calls `recordSplitTime()`, whose body is empty.
On a forward start-line wrap outside the before-start and standing-start cases, it interpolates
`delta = (length - previous) * CLOCK_STEP / (length - previous + current)` (`CLOCK_STEP = 50`) and sets the crossing
timestamp to `(race->clock + delta) / 3` ms. Equal distances before and after the line give `delta = 25`; at
`race->clock = 3000`, the new `lapStartTime` is `(3000 + 25) / 3 = 1008` ms. `handleLapCompletion()` is likewise empty,
while its caller still increments `car->lap`, resets `car->lapTopSpeed` and `car->penaltyFlags`, and updates
`car->lapStartTime`. Separately, `formatLapTime()` outputs `"--:--:---"` for `NO_LAP_TIME` (`359999999`) but allocates
only two minute characters via repeated subtraction of 600,000 ms: an input of 6,000,000 ms (100 minutes) writes
`'0' + 10 = ':'` as the first character.

Proof: `src/race/race_timing.cpp`, `processLapAndSplitCrossings()`; `src/race/lap_time.cpp`, `recordSplitTime()`, `handleLapCompletion()`, `formatLapTime()`; `include/race/race_simulation.h`, `NO_LAP_TIME`, `CLOCK_STEP`.

### The curved camera sampler searches at a 16-byte stride and evaluates at 56 bytes

`CameraPath` overlays `CameraPathPoint points[1]` (4 floats, 16 bytes) and `CameraPathCurve curves[1]` (16-byte start
point, 1 float scale, and 9 cubic coefficients = 14 floats, 56 bytes) in one union. `getCurvedPathLength()` sums
`curves[i].start.length` at 56-byte stride, whereas `sampleCurvedPath()` scans for the active segment using
`path->points[i].length` at 16-byte stride. At `i = 1`, `points[1].length` reads `curves[0].scale` (offset 16 of the
first curve) rather than `curves[1].start.length` (offset 56). Given two curves with `start.length = 10`, first
`scale = 2`, and `distance = 0.75` (`remaining = 15`), `i = 0` subtracts 10 leaving 5, `i = 1` reads scale 2 leaving 3,
and the loop terminates with `i = 2`, indexing `path->curves[2]` out of bounds even after clamping `distance` to
`[0.0, 1.0]`.

Proof: `include/race/course.h`, `CameraPathPoint`, `CameraPathCurve`, `CameraPath`; `src/race/course_surface.cpp`, `getCurvedPathLength()`, `sampleCurvedPath()`.

## Sound and moving pictures

### Sequencer fades discard the division remainder

For a nonzero volume change over `ticks = max(1, milliseconds * rate / 1000)` updates, `startVolumeFade()` stores
`step = difference / ticks`, `remainder = difference % ticks`, `error = ticks >> 1`, and `direction = ±1` (when
`remainder != 0`). `stepVolumeFade()` decrements `fade->error -= fade->remainder` on every tick, then tests
`if (fade->remainder < 0)` instead of `if (fade->error < 0)`. Because `remainder` is computed from the positive
magnitude `difference`, `remainder < 0` is always false and the remainder correction never fires. A fade of +10 over
3 ticks (`step = 3`, `remainder = 1`, `error` stepping `1 -> 0 -> -1 -> -2`) returns deltas `3, 3, 3` summing to 9 (or
`-9` in reverse); any change smaller than `ticks` returns only zeros. `updateSequencer()` calls `stepVolumeFade()` for
both per-sequence and global sequencer fades.

Proof: `src/sound/bank_upload.c`, `startVolumeFade()`, `stepVolumeFade()`; `src/sound/sequencer.c`, `updateSequencer()`; `include/sound/sound_driver.h`, `SeqFadeState`.

### The last two effect priorities can wrap before the engine priority does

For non-primary cars, `EntrySound::update()` computes `priority = (int)distance * 6`, then passes `priority + 0`
through `priority + 5` to engine, exhaust, turbo, kerb, squeal, and off-road voices. `setEngineSoundPriority()` and
`setVoicePriority()` store priority in an `unsigned char` (lower byte = higher priority). At `distance = 42`, the base
priority is `252`: turbo (`254`) and kerb (`255`) remain near the bottom of the scale, while squeal (`256 mod 256 = 0`)
and off-road (`257 mod 256 = 1`) wrap to the highest priorities before the engine voice wraps at `distance = 43`
(`258 mod 256 = 2`). The primary car starts at priority `0` regardless of distance.

Proof: `src/race/entry_sound.cpp`, `EntrySound::update()`; `src/sound/sound_voice_params.cpp`, `updateEffectVoice()`; `src/sound/sequencer.c`, `setEngineSoundPriority()`; `include/sound/sound_driver.h`, `SoundVoice`; `src/sound/sound_voice.S`, `allocateSoundVoice()`, `setVoicePriority()`.

### Positive pan favours opposite channels for sustained effects and impacts

In `EntrySound::update()`, `pan = params->position[0] / distance`. Sustained car sounds compute
`leftGain = (pan + 1.0f) * gain * 0.5f` and `rightGain = (1.0f - pan) * gain * 0.5f`, so `pan = +1.0` sends `gain` to
the left channel and `0` to the right channel. In the same function, impact playback converts the same `pan` to
`position = (int)((pan + 1.0f) * 0.5f * 127.0f) = 127` and passes it through `playSoundEffect()` and `playSoundSample()`
to `panSoundVolume()`, which multiplies left by `g_soundPanTable[127 - 127] = g_soundPanTable[0] = 0` and right by
`g_soundPanTable[127] = 16384`, shifting right by 14 to yield `0` on the left and full level on the right. This is the
exact channel arithmetic of both code paths, independent of external speaker wiring.

Proof: `src/race/entry_sound.cpp`, `EntrySound::update()`; `src/sound/sound_voice_params.cpp`, `playSoundEffect()`, `playSoundSample()`; `src/sound/voice_update.c`, `panSoundVolume()`; `src/sound/bank_upload.c`, `g_soundPanTable`.

### A movie callback with no direct calls is registered by the C++ player

`videoCallback()` (`src/movie/movie_demux.c`) has no direct call instruction in the tree, because
`tmpMpeg::beginPlayback()` passes its function pointer to `videoDecSetStream()` for stream `(0, 0)`. In the same
subsystem, `tmpMpeg::startMainThread()` assigns `tmpMpeg::mainThread` as a kernel thread entry point,
`displayMpegPath3::init()` registers `handleMovieVblank()` and `handleMovieDmaDone()` with the EE interrupt and DMA
controllers, and the compiler-emitted nine-slot virtual tables for `displayMpegPath3` and `displayMpegPath2` place
`displayMpegPath2::fini` in slot 2.

Proof: `src/movie/tmpmpeg.cpp`, `tmpMpeg::beginPlayback()`, `tmpMpeg::startMainThread()`; `src/movie/movie_demux.c`, `videoCallback()`; `src/movie/display_mpeg_path3.cpp`, `displayMpegPath3::init()`, `handleMovieVblank()`, `handleMovieDmaDone()`; `src/movie/display_mpeg_path2.cpp`, `displayMpegPath2::fini()`.

## Toolchain, SDK, and lineage forensics

### The 1.4.4 boot image coexists with distinct library version tags

`initializeIop()` reboots the IOP with `"cdrom0:\IOPRP144.IMG;1"`, which is an external IOP image rather than an EE
link input. Inside `PAPX_902.03`, the six Sony library identification strings carry distinct major/minor suffixes and
spacing:

| Tag string (verbatim) | Source object |
| --- | --- |
| `"PsIIlibgraph14"` | `src/graphics/pgl/pglu_textures.c`, `gLibgraphVersion` |
| `"PsIIlibpad  143"` (two spaces before `143`) | `src/sdk/libpad/libpad.c`, `gPadVersion` |
| `"PsIIlibcdvd 144"` | `src/sdk/libcdvd/cdvd_rpc.c`, `gCdvdVersion` |
| `"PsIIlibmpeg 14"` | `src/sdk/libmpeg/mpeg_stream.c`, `gMpegVersion` |
| `"PsIIlibipu  14"` (two spaces before `14`) | `src/sdk/libipu/libipu.c`, `gIpuVersion` |
| `"PsIIlibkernl144"` | `src/sdk/libkernl/kernel_runtime.c`, `gLibkernlVersion` |

Proof: `src/app/main.cpp`, `initializeIop()`; `src/graphics/pgl/pglu_textures.c`, `gLibgraphVersion`; `src/sdk/libpad/libpad.c`, `gPadVersion`; `src/sdk/libcdvd/cdvd_rpc.c`, `gCdvdVersion`; `src/sdk/libmpeg/mpeg_stream.c`, `gMpegVersion`; `src/sdk/libipu/libipu.c`, `gIpuVersion`; `src/sdk/libkernl/kernel_runtime.c`, `gLibkernlVersion`.

### The reproduction recipe uses the July compiler with three distinct fixes

Byte-exact reproduction of `PAPX_902.03` combines Sony EB-S8220 `ee-gcc 2.9-ee-990721` with three documented 1999
fixes: the four-hunk FDIV machine-description workaround (emitting two `nop` instructions before affected `div.s`,
`sqrt.s`, and `rsqrt.s` patterns), the 16 September 1999 `save_restore_insns` fix bracketing the register-mode scan
with `push_topmost_sequence` and `pop_topmost_sequence`, and the 4 November 1999 `reload_reg_free_for_value_p` fix in
`reload1.c`, paired with assembler `ee-as 2.9-ee-991111-01`. Recorded build comparisons link the September fix to
`initializeRaceSimulation()`, `pglApplyColorMaterial()`, and `pglMaterialfv()`, and the November fix to newlib's
`_vfprintf_r` in `src/lib/libc/stdio/vfprintf.c` while keeping July's `float_to_si` library-call codegen. This
identifies a reproducing toolchain rather than a unique studio installation or build date.

Proof: `docs/building.md`; `src/race/race_step.cpp`, `initializeRaceSimulation()`; `src/graphics/pgl/pgl_material.c`, `pglApplyColorMaterial()`; `src/graphics/pgl/pgl_material_float.c`, `pglMaterialfv()`; `src/lib/libc/stdio/vfprintf.c`; `src/lib/libgcc/fp-bit.c`.

### The Gran Turismo 2 voice scan grows by four bytes per record while the sector insertion asymmetry survives

Comparing `PAPX_902.03` against the PlayStation release of *Gran Turismo 2* (separate comparative source, not a second
PS2 build) shows two direct code-level correspondences:

- In `allocateSoundVoice()` (`src/sound/sound_voice.S`), the EE voice-table address arithmetic computes `(4i + i) * 8 + 4i = 44i`
  bytes per `SoundVoice` entry, adding one 4-byte word to the PlayStation *Gran Turismo 2* resident voice allocator's
  `(4i + i) * 8 = 40i` stride (growing the 24-voice array by 96 bytes). Both implementations offset by `+8` from the
  state base, wrap after index 23, test and lock the status byte at displacement `+4`, and recheck byte `+0` after a
  PlayStation-era load-delay `nop`.
- In `recordSectorCrossing()` (`src/race/race_timing.cpp`), inserting an earlier sector timestamp shifts `sectorTimes`
  without shifting `sectorCars`, matching the exact insertion omission in *Gran Turismo 2*'s PlayStation race overlay
  sector-timing routine.

These two correspondences establish direct code lineage in the sound driver and race timing without claiming identity
of complete instruction streams or source trees.

Proof: `src/sound/sound_voice.S`, `allocateSoundVoice()`; `include/sound/sound_driver.h`, `SoundVoice`; `src/race/race_timing.cpp`, `recordSectorCrossing()`. Comparative reference: PlayStation *Gran Turismo 2* resident sound-voice allocator and race-overlay sector-crossing routine.
