# Festival and replay

A demo race runs under `RacePS2Festival` (inheriting from `RaceBase`, `src/race/race_base.cpp`,
`src/race/race_festival.cpp`, `include/race/race.h`, `include/race/race_festival.h`), bound to the six-entry `RaceContext`
allocated by `createRaceContext()` (`src/race/entry_factory.cpp`) with default `timeLimit = 2 * 60 * FRAME_RATE = 7200`
frames (120 seconds at 60 Hz). Replays do not save vehicle position snapshots; they replay recorded 12-byte `DriverInput`
structures from `g_raceInputRecording` (`0x006cd560` in `src/race/race_input.cpp`: 8 bytes for `position` and `count` plus
`RECORDING_LENGTH = 7260` × 12-byte entries = 87,128 bytes total).

## Lifecycle, modes, and pause state machine

`RacePS2Festival::start(mode)` resets `finished = 0`, calls `race->resetClock()` (`timeRemaining = timeLimit`), assigns
`camera.focusCar = cars[0]`, attaches `RaceInput` to `cars[0]` only when `mode != RACE_DEMO` (`RACE_PLAYER = 0`,
`RACE_REPLAY = 1`, `RACE_DEMO = 2`), sets `input->playback = mode`, calls `rewindRaceInputRecording()`, seeds particles
and flare, initializes the simulation via `RaceBase::start()`, and uploads course textures with `PGL_GIF_PATH` disabled.

```mermaid
stateDiagram-v2
  [*] --> START : "RacePS2Festival::start(mode) [rewind recording, resetClock 7200]"
  START --> RUNNING : "setFrameObject(&race)"
  RUNNING --> RUNNING : "held == 0x0101 (L2+Select exact) -> return early"
  RUNNING --> RUNNING : "tickClock() -> course->update() -> stepRaceSimulation() -> camera -> sounds -> particles"
  RUNNING --> PAUSED : "pressed BUTTON_START -> stopSounds()"
  PAUSED --> RUNNING : "RacePause::CONTINUE -> startSounds()"
  PAUSED --> FINISHED_EXIT : "RacePause::QUIT -> finish(RACE_QUIT)"
  RUNNING --> FINISHED_LATCH : "isRaceInputRecordingDone() || isTimeUp() -> stopSounds(), finished=1"
  FINISHED_LATCH --> FINISHED_EXIT : "next update() -> finish(RACE_FINISHED)"
  FINISHED_EXIT --> [*] : "RaceBase::finish() -> setFrameObject(0) + WakeupThread()"
```

- **Freeze chord:** before checking `paused`, `RacePS2Festival::update()` tests
  `input->getHeldButtons() == (BUTTON_L2 | BUTTON_SELECT)` (`0x0101`). On exact equality it returns immediately,
  leaving `runFrameThread()` drawing the frozen scene and polling audio/controllers without ticking the clock, physics,
  pause menu, or particles ([findings.md](../findings.md)).
- **Timeout vs recording limit:** on `RACE_PLAYER`, `isRaceInputRecordingDone(0)` returns `1` at `position >= 7260`; on
  `RACE_REPLAY`, `isRaceInputRecordingDone(1)` returns `1` at `position == count`; on `RACE_DEMO`, only
  `RaceContext::isTimeUp()` (`timeLimit && timeRemaining <= 0`) terminates the run. Setting `timeLimit = 0` disables
  the frame-clock timeout completely.
- **Two-frame finish handoff:** reaching completion sets `finished = 1` and calls `stopSounds()`; on the **next**
  `update()`, `if (finished)` calls `finish(RACE_FINISHED)`, which stops sounds, clears `setFrameObject(0)`, and wakes
  `main()`. Choosing `RacePause::QUIT` calls `finish(RACE_QUIT)` immediately on that frame.

## Worked recording, replay, and pause boundary traces

1. **One-record player run and replay:**
   - During `RACE_PLAYER`, `rewindRaceInputRecording()` sets `position = 0` without zeroing `count`. Recording one
     `DriverInput` via `recordRaceInput()` writes `records[0]`, increments `position` to `1`, and assigns
     `count = position = 1`. Recording stops silently once `position >= 7260`.
   - Entering `RACE_REPLAY` rewinds `position = 0` while preserving `count = 1`.
   - The first `readRecordedRaceInput()` returns `&records[0]` and increments `position` to `1`. On that same frame,
     `isRaceInputRecordingDone(1)` sees `position == count` (`1 == 1`) and latches `finished = 1`.
   - Any further call to `readRecordedRaceInput()` sees `position >= count` and returns `&g_emptyRaceInputRecord` (12
     zero bytes at `0x0026c268` in `src/race/race_input.cpp`) without incrementing `position`.
2. **Simultaneous pause buttons (`RacePause::update()`):** in `src/race/race_pause.cpp`, `if (buttons & BUTTON_UP)` sets
   `selection = CONTINUE`, immediately followed by `if (buttons & BUTTON_DOWN)` setting `selection = QUIT`, followed by
   `if (buttons & (BUTTON_CIRCLE | BUTTON_CROSS)) return selection;`. Pressing Up, Down, and Cross on the same frame
   therefore returns `QUIT` because the Down assignment overwrites Up before confirmation is tested. Pressing Triangle
   or Square without Circle or Cross returns `1` (`CONTINUE`).

Proof: `src/race/race_base.cpp`, `RaceBase::start()`, `RaceBase::finish()`; `src/race/race_festival.cpp`, `RacePS2Festival::start()`, `RacePS2Festival::update()`; `src/race/entry_list.cpp`, `RaceContext::resetClock()`, `RaceContext::tickClock()`, `RaceContext::isTimeUp()`; `src/race/entry_factory.cpp`, `createRaceContext()`; `src/race/race_entry.cpp`; `src/race/race_input.cpp`, `rewindRaceInputRecording()`, `recordRaceInput()`, `readRecordedRaceInput()`, `isRaceInputRecordingDone()`; `src/race/race_pause.cpp`, `RacePause::update()`; `src/ai/ai_driver.cpp`; `include/race/race.h`, `include/race/race_festival.h`, `include/race/race_input.h`; `src/race/race_input.cpp`, `g_raceInputRecording`, `g_emptyRaceInputRecord`.
