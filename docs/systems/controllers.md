# Controllers

Controller I/O crosses from `SIO2MAN.IRX` and `PADMAN.IRX` on the IOP through `src/sdk/libpad/libpad.c` into 256-byte
DMA-aligned buffers in `g_padDmaBuffers` (`0x006e29d0`, 2 ports × 4 slots × 256 bytes = 2,048 bytes in
`src/system/pad_port.cpp`). Although `ControlManagerClass` reserves eight `PSPort` descriptors (`SLOT_COUNT = 8`,
`SLOTS_PER_PORT = 4`), `ControlManagerClass::initialize()` and `ControlManagerClass::update()` open and poll only slot
`0` of each port (`slots[0]` and `slots[4]`).

## Per-frame polling and motor output

On every frame, `runFrameThread()` calls `g_controllerManager.update()` (`src/system/pad_manager.cpp`) before stepping
the active `GameObject`:

```mermaid
sequenceDiagram
  participant Frame as runFrameThread()
  participant Mgr as ControlManagerClass::update()
  participant Port as PSPort::update() / read()
  participant Ctrl as Control::update()
  participant Race as RaceInput::read() / setMotors()

  Frame->>Mgr: update()
  Mgr->>Port: slots[0].update(), slots[4].update()
  Note over Port: scePadRead() -> detect DualShock 2 pressure mode -> scePadSetActDirect(motors) -> clearMotors()
  loop each attached Control in linked list
    Mgr->>Mgr: control->previousButtons = control->buttons
    Mgr->>Port: source->read(control) [invert report[2..3] ^ 0xffff, copy analog[0..15]]
    Mgr->>Ctrl: control->update() [synthesise 0/128 analog bytes if mode != CONTROL_PRESSURE]
  end
  Note over Race: During race step: RaceInput::read() records or replays 12-byte DriverInput; setMotors() writes next-frame motors[]
```

- **Device identification and pressure activation:** `PSPort::update()` (`src/system/pad_port.cpp`) checks
  `scePadRead(port, slot, report) <= 0 || report[0]`. A nonzero status marks `CONTROL_DISCONNECTED`. When connected,
  `report[1]` is matched against `g_padTypes` to set `mode` (`CONTROL_DIGITAL` or `CONTROL_PRESSURE`) and `type`. If
  `mode != CONTROL_PRESSURE` and `scePadInfoPressMode()` returns `1`, `scePadEnterPressMode()` requests analog button
  pressure mode.
- **Actuator configuration and output:** once `scePadGetState()` reaches `PAD_FIND_CTP1` (2) or `PAD_STABLE` (6),
  `scePadInfoAct(port, slot, -1, 0)` queries actuator count (`count > 0`), writes identity indices `0..count-1` and
  `255` padding into `alignment[0..5]`, and registers it with `scePadSetActAlign()`. Whenever `actuatorCount > 0`,
  `PSPort::update()` sends the queued `motors[]` bytes via `scePadSetActDirect()` and immediately clears `motors[]` for
  the next frame. Returning motor commands are therefore written by consumers during frame $n$ and transmitted during
  frame $n + 1$'s `PSPort::update()`.
- **Edge detection:** `Control` (`src/system/control.cpp`, `include/system/control.h`) exposes `getHeldButtons()` (`buttons`),
  `getPressedButtons()` (`buttons & ~previousButtons`), and `getReleasedButtons()` (`~buttons & previousButtons`). On
  non-pressure controllers, `Control::update()` populates `analog[ANALOG_LEFT..ANALOG_R2]` with `128` for held bits and
  `0` for released bits.

## Worked input, pressure, and vibration traces

1. **Active-low button decoding:** `PSPort::read()` decodes raw report bytes `report[2]` and `report[3]` as
   `((report[2] << 8) | report[3]) ^ 0xffff`. Connected bytes `ff bf` yield `0xffbf ^ 0xffff = 0x0040` (`BUTTON_CROSS`).
   With `previousButtons == 0`, `getPressedButtons()` returns `0x0040`; holding the same bytes on the next frame yields
   `0x0040 & ~0x0040 = 0`. On disconnect (`CONTROL_DISCONNECTED`), `PSPort::read()` sets `mode = type = -1`,
   `buttons = 0`, and zeroes all 16 `analog[]` bytes.
2. **Digital vs pressure `RaceInput::read()`:** in `src/race/race_input.cpp`, `CONTROL_DIGITAL` extracts single-bit
   throttle `(buttons >> 6) & 1 = 1` for Cross and steering `+2` (Left), `-2` (Right), or `0`. In `CONTROL_PRESSURE`,
   `scalePadPressure(p)` computes `min(p * 2, 256)` and `RaceInput::read()` multiplies by 16:
   - Cross pressure `127` gives `scalePadPressure(127) * 16 = 254 * 16 = 4064`.
   - Cross pressure `128` and `255` both saturate `scalePadPressure()` at `256`, yielding `256 * 16 = 4096`.
   - Steering uses pressure Left/Right (`x = right - left + 256`) when either is nonzero, otherwise
     `g_stickResponse[analog[ANALOG_LEFT_STICK_X]] * 2`, then stores `(256 - x) * 16`.
3. **Single-actuator motor mapping:** `RaceInput::setMotors()` returns immediately if `playback != 0` or
   `vibration == 0`, clamps both signed inputs to `[0, 255]`, and when `getActuatorCount() == 1` maps `(small, large)`
   as: if `small == 0`, `small = (large > 96)`; then `large = small`, `small = 64`. Thus with one actuator, vibration
   enabled, live play, and `small = 0`, input `large = 96` writes `(64, 0)` whereas `large = 97` writes `(64, 1)`.

Proof: `src/sdk/libpad/libpad.c`; `src/system/pad_port.cpp`, `ControlManagerClass::PSPort::open()`, `ControlManagerClass::PSPort::update()`, `ControlManagerClass::PSPort::read()`, `g_padDmaBuffers`; `src/system/pad_manager.cpp`, `ControlManagerClass::initialize()`, `ControlManagerClass::update()`; `src/system/control.cpp`, `Control::update()`, `Control::getPressedButtons()`; `src/race/race_input.cpp`, `scalePadPressure()`, `RaceInput::read()`, `RaceInput::setMotors()`; `include/sdk/pad_internal.h`, `include/system/control.h`, `include/race/race_input.h`.
