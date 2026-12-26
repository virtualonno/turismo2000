# Race HUD

Race instruments render onto the 640×224 `PGL_PSMCT32` display surface only during player races (`!getInput()->playback`),
after `pglAccum(PGL_ACCUM_LOAD, 1.0f)` copies the 3D scene into the frame buffer. `RaceDisplay::draw()`
(`src/race/race_display.cpp`) binds the display surface, selects `camera->car->vehicle`, and calls `drawRaceHud()`
(`src/hud/race_hud.cpp`) with that `RaceVehicle` and `race->timeRemaining` (remaining 60 Hz frames). Neither replays
nor demo runs invoke `RaceDisplay::draw()`.

## Draw sequence, textures, and shared transient buffers

`src/hud/race_hud.cpp` (via `include/hud/race_hud_data.inc`, `.data` start `0x0026dbd0`, 131,472 bytes total) holds the 128×128×4-byte tachometer face
(`g_tachometerFace`, 65,536 bytes), the 64×256×4-byte position strip (`g_positionPixels`, 65,536 bytes), and HUD quad
vertices/colours/UVs. Both texture uploads swap `g_appDisplay.transientTextures`, switch to `PGL_GIF_PATH` for
`pglWritePixels()`, return to `PGL_VIF_PATH`, and call `TransientTextureBuffers::synchronizePaths()` before drawing.

```mermaid
flowchart LR
  GATE{"!getInput()->playback?"} -->|"no (replay/demo)"| SKIP["skip RaceDisplay::draw()"]
  GATE -->|"yes (player)"| FACE["drawTachometerFace() [GIF 128x128x4 = 65536 B -> syncPaths -> VIF]"]
  FACE --> NDL["drawTachometerNeedle(rpm, 8000) [tip + tail]"]
  NDL --> SPD["drawSpeed((int)(displayedSpeed / 100.0f)) [font 4 digits, font 2 km/h]"]
  SPD --> GR["drawGear(gear, driveState==DRIVE_ENGAGED)"]
  GR --> POS["drawRacePosition(racePosition) [GIF 64x64x4 = 16384 B -> syncPaths -> VIF shadow+strip]"]
  POS --> TL["drawTimeLimit(frames / 60)"]
  TL --> Z{"seconds == 0?"}
  Z -->|"yes"| GO["GAME OVER [font 4, (234, 224)]"]
  Z -->|"no"| RST["restore PGL_BLEND_ALPHA 0.5, disable blend"]
  GO --> RST
```

## Worked instrument arithmetic and boundary cases

1. **Tachometer needle (`drawTachometerNeedle()`):** computes single-precision `angle = rpm * -214.0f / 8000 + 72.0f`
   with no upper or lower clamp and rotates both needle tip and tail by `angle`. At `rpm = 4000`,
   `4000 * -214 / 8000 + 72 = -35` degrees.
2. **Speed readout (`drawSpeed()`):** zeroes all 64 bytes of `text` (protecting against `sprintf()` omitting a NUL
   terminator, see [findings.md](../findings.md)), formats `int(displayedSpeed / 100.0f)` with `"%d"`, and walks
   backward from the last digit, placing `text[i + 1] = 0` on each iteration and stepping `x` left by 18 pixels from
   `x = 124`, `y = 136`. For `displayedSpeed = 12399`, truncation gives `123`: `'3'` draws at `(124, 136)`, `'2'` at
   `(106, 136)`, and `'1'` at `(88, 136)` in font 4, followed by `"km/h"` at `(96, 158)` in font 2.
3. **Gear panel (`drawGear()`):** writes `'R'` when `gear <= 0`, otherwise calls `sprintf()` and forces `text[1] = 0`
   so only one character prints at `(122, 94)`. When `driveState == DRIVE_ENGAGED`, it uses bright RGB; during shifts or
   disengagement it halves red, green, and blue.
4. **Position strip (`drawRacePosition()`, `include/hud/race_hud.h`):** all six rank graphics live in one 64×256 `PSMCT32`
   array (`POSITION_WIDTH = 64`, `POSITION_COUNT = 6`, row stride `POSITION_ROWS = 34`, transfer height 64 rows =
   `64 × 64 × 4 = 16,384` bytes = `0x4000` bytes). `index = clamp(position - 1, 0, 5)`:
   - Position `0` clamps to `index = 0` (row `0`, byte offset `0x0000`).
   - Position `3` (`index = 2`) starts at row `2 × 34 = 68`, byte offset `68 × 64 × 4 = 17,408 = 0x4400`, uploading rows
     `68–131` (sharing 30 rows with position 4, which starts at row `102`).
   - Position `7` clamps to `index = 5` (row `170`, byte offset `170 × 256 = 43,520 = 0xaa00`, uploading rows `170–233`,
     still within the 256-row array).
   The shadow pass draws `g_positionVertices` with texturing disabled; the textured pass re-enables texturing with
   `g_positionUv`.
5. **Countdown timer vs `RaceContext::isTimeUp()`:** `drawRaceHud()` passes `frames / FRAME_RATE` (`frames / 60`) to
   `drawTimeLimit()`, which switches colour to red below `10` seconds and draws `"GAME OVER"` whenever `seconds == 0`:
   - At `599` frames: `599 / 60 = 9` seconds (red text, no `"GAME OVER"`).
   - At `60` frames: `60 / 60 = 1` second.
   - At `59` frames: `59 / 60 = 0` seconds — the HUD displays `0 sec.` and `"GAME OVER"`, while
     `RaceContext::isTimeUp()` (`timeLimit && timeRemaining <= 0`) remains `0` for another 59 frames.
   - At `0` frames (with `timeLimit > 0`): both `drawTimeLimit()` and `isTimeUp()` agree.

Proof: `src/race/race_display.cpp`, `RaceDisplay::draw()`; `src/hud/race_hud.cpp`, `drawTachometerFace()`, `drawTachometerNeedle()`, `drawSpeed()`, `drawGear()`, `drawRacePosition()`, `drawTimeLimit()`, `drawRaceHud()`; `src/race/race_festival.cpp`, `RacePS2Festival::draw()`; `src/race/entry_list.cpp`, `RaceContext::isTimeUp()`; `src/graphics/buffer_pool.cpp`, `TransientTextureBuffers::swap()`, `TransientTextureBuffers::synchronizePaths()`; `include/hud/race_hud.h`, `include/race/race_festival.h`, `include/hud/race_hud_data.inc`.
