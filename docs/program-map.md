# Program map

`PAPX_902.03` is a single Emotion Engine ELF32 little-endian MIPS R5900 executable (`e_flags = 0x20924001`, EABI64:
32-bit pointers, 64-bit `long`, 16-byte quadwords). One `RWX` `PT_LOAD` segment aligned to `0x1000` maps `.text` at
`0x00200000`–`0x0026627c` and extends through `.bss` to `_end = 0x006f0e54`, with `_gp = 0x002ba3f0`, startup stack
base `_stack = 0x01f00000` (`_stack_size = 0x00100000`, 1 MiB), and `_heap_size = 0xffffffff`.

## Hardware address spaces and frame constraints

Four separate address spaces govern the software architecture:

- **Emotion Engine main RAM (32 MiB):** holds `PAPX_902.03`, the kernel stack/heap above `_end`, the 1 MiB menu heap,
  the `0x788080`-byte course arena, the `0xc1ec80`-byte movie arena, and two 2 MiB DMA display-list buffers
  (`g_bootDmaPacketBufferA` at `0x002b5280` and `g_bootDmaPacketBufferB` at `0x004b5280`). Data written by the IOP or
  shared with DMA is accessed via the uncached alias (`addr | 0x20000000`) or flushed through `FlushCache(0)` /
  `sceSifWriteBackDCache`.
- **EE scratchpad RAM (`0x70000000`, 16 KiB):** used by `libmpeg` for two 6,912-byte `MpegScratchBuffer` blocks
  (`0x70000000`–`0x700035ff`) followed by the macroblock prediction buffer at `0x70003600` ([MPEG and IPU](systems/mpeg-and-ipu.md)).
- **Graphics Synthesizer local memory (4 MiB = 1,048,576 32-bit words):** addressed in 32-bit words by `AppDisplay`
  (32 allocator runs of `0x8000` words) and in 64-word blocks or 2,048-word pages by GS hardware registers. Two 640×224
  `PSMCT32` display surfaces occupy `0x00000` and `0x28000`; transient uploads occupy `0xd8000` and `0xe8000`; the font
  starts at `0xf8000` ([display and DMA](systems/display.md)).
- **I/O Processor (IOP) RAM and SPU2 memory:** completely disjoint from EE main RAM. `initializeIop()` reboots the IOP
  with `IOPRP144.IMG;1` and loads six IRX drivers (`sio2man`, `padman`, `rspu2drv`, `libsd`, `sdrdrv`, `cdstream`).
  All six MIPS I R3000A `ET_MIPS_IOP` drivers (216,190 bytes across 238 pure C units: Polyphony Digital's custom
  `CDSTREAM.IRX` under `src/iop/cdstream/` and all five Sony SDK 1.4.4 drivers under `src/iop/sdk/`) are reconstructed
  byte-exact ([executables and IOP drivers](history.md)); only Sony's ROM replacement image `IOPRP144.IMG` remains
  external. The EE never executes IOP code; all controller, CD/DVD, SPU2 voice, and CD-stream requests cross SIF DMA
  channels 5 and 6 ([IOP and RPC](systems/iop-and-rpc.md)).

Display timing is interlaced NTSC at 60 fields per second (`FRAME_RATE = 60`). While the frame thread builds the next
field's VIF1 (`0x10009000`) and GIF (`0x1000a000`) DMA chains in one 2 MiB buffer, hardware executes the previous
field's chains from the other buffer. Startup clears `.sbss` and `.bss` from `_fbss = 0x002b2f80` in 16-byte quadwords,
writing through `0x006f0e6f` (28 bytes past `_end`, see [findings.md](findings.md)).

## Boot sequence and game steps

`_start` (`src/app/crt0.S`, `0x00200008`, behind two `nop` instructions) clears BSS, runs `SetupThread` (syscall 60)
and `SetupHeap` (syscall 61), flushes caches, enables interrupts, and calls `main()` (`src/app/main.cpp`). After IOP
reboot, volume directory load, `pglInit()`, IOP heap setup, and `playAttractMovie()`, `main()` initializes display,
controllers, font, sound, car models, and the six-entry `RaceContext`, starts the priority-6 frame thread
(`startFrameThread()`, `0x18000`-byte stack at `0x006b5280`), lowers its own priority to 12, and enters an infinite
`GameStep` loop where each step installs a `GameObject` client and sleeps until the client wakes it.

```mermaid
flowchart TD
  A["_start() 0x00200008 (sq 16 B, syscalls 60/61)"] --> B["main() -> initializeIop() (IOPRP144.IMG + 6 IRX)"]
  B --> C["openVolume() 4096 B -> pglInit() -> sceSifInitIopHeap() -> playAttractMovie()"]
  C --> D["display, pads, font, sound, cars -> createRaceContext() -> startFrameThread() 0x18000 B"]
  D --> E["playOpeningImages() -> pglSyncFrames(2) -> runTopMenu()"]
  E -->|"menu result 0 (confirm 0x0860)"| F["copy MenuSettings -> RACE_PLAYER (7200 ticks)"]
  E -->|"menu result nonzero (timeout)"| G["RACE_DEMO (no player input)"]
  F -->|"result != RACE_QUIT"| H["RACE_REPLAY (reuse course arena)"]
  F -->|"RACE_QUIT"| I["shutdownCourseArena()"]
  H --> I
  G --> I
  I --> J["runTopMenu()"]
  J -->|"result 0"| F
  J -->|"result nonzero"| G
```

`MenuSettings` stores `(color, variant, transmission, vibration)`, initialized to `(0, 0, 0, 1)`. Menu confirmation
accepts Start, Circle, or Cross (`CONFIRM_BUTTONS = 0x0860`), not Start alone. On a zero return from `runTopMenu()`,
`main()` copies `color` verbatim and normalizes the other three fields with `!= 0`: a boundary test tuple
`(4, 2, 0, -1)` copies `(4, 1, 0, 1)` to `context->entries->cars[0]`. A nonzero demo return skips the copy and starts
`RACE_DEMO` with `car->input = 0`. When a race ends, `RaceBase::finish()` posts `setFrameObject(0)` and wakes the main
thread; `STEP_RACE` frees course textures and enters `STEP_REPLAY` while keeping the course arena mapped, whereas
`RACE_QUIT` calls `shutdownCourseArena()` before returning to `STEP_MENU`.

## Subsystem chapters

Every subsystem chapter under `docs/systems/` corresponds to real matched units in `PAPX_902.03`, grouped by
architectural layer:

### Platform and runtime

- [Boot and memory](systems/boot-and-memory.md): `_start` BSS clear, kernel heap, `pdistd::Allocator` race/menu heaps, and 64-byte-aligned `UnitArena<64>` course storage.
- [IOP and RPC](systems/iop-and-rpc.md): SIF0/SIF1 command dispatcher, 32-slot RPC packet pools, uncached aliases, and file/kernel RPC.
- [Disc and volume](systems/disc-and-volume.md): `GT2K.VOL` 4,096-byte directory parser, big-endian lookup, sector rounding, and `sceCdRead()` retry loop.
- [Display and DMA](systems/display.md): 640×448 interlaced NTSC setup, frame-thread cadence, dual 2 MiB packet buffers, GS 32-run allocator, and `pglNewFrame()` packet headers.
- [Controllers](systems/controllers.md): `ControlManagerClass`, 2×4×256-byte DMA pad buffers, DualShock 2 pressure scaling, and actuator motor mapping.
- [Text and formatting](systems/text-and-formatting.md): `GameFont` five-size glyphs, `pdistd::formatToTarget()` 8-byte argument stride, and `pgluPrintf()` GS text sprites.

### Menu and presentation

- [Menu flow](systems/menu-flow.md): `TaikenSequence` screen state machine, 900-frame title timeout, `MenuRange`, and choice rules.
- [Menu objects and scripts](systems/menu-objects-and-scripts.md): `ObjectRoot` update/removal lifecycle, GNU v2 member-function dispatch, and the 24-opcode `ScriptTrack` interpreter.
- [Showroom](systems/showroom.md): `g_menuShowroom`, 256×256 reflection upload, normal/mirrored passes, antialiasing pass toggle, and wheel transforms.
- [The renderer](systems/renderer.md): PGL/PGLU state machine, dual VIF1/GIF paths, interrupt rendezvous, VU0 matrix memory, and 1,147-instruction VU1 microcode upload.
- [Meshes and reflections](systems/meshes-and-reflections.md): `CarModel` three-level LOD, `drawMesh()`/`drawMeshPart()` six pass lists, VU0 clip flags, and dynamic environment-map composition.
- [Race effects](systems/race-effects.md): `UTexPool` 256-entry tire smoke, 500-particle `ParticleField` wrap-around volume, and `PgluFlare` lens-flare mask.
- [Race HUD](systems/race-hud.md): tachometer face and needle, speed digits, gear indicator, 64×256 position strip arithmetic, and countdown timer.

### Race and simulation

- [Festival and replay](systems/festival-and-replay.md): `RacePS2Festival` lifecycle, 7,200-frame clock, 87,128-byte `g_raceInputRecording` buffer, pause menu, and the L2 + Select freeze chord.
- [Timing and order](systems/timing-and-order.md): `stepRaceSimulation()` order, 3,000-unit simulation clock, four-sector split interpolation, insertion-sort ranking, and gap time scaling.
- [Car setup](systems/car-setup.md): 14-row `g_raceCarSpecs` conversion, tyre geometry, engine/transmission curves, and fixed-point table interpolation.
- [Drivetrain and grip](systems/drivetrain-and-grip.md): throttle rev-limiter hysteresis, longitudinal/lateral slip curves, differentials, gear shifting, and longitudinal/yaw integration.
- [Body motion and feedback](systems/body-motion-and-feedback.md): four-wheel surface probes, suspension spring/damper/anti-roll forces, body lean integration, compression lift, and render-pose axis conversion.
- [Course and surface](systems/course-and-surface.md): contiguous `CourseScene` / `CourseData` / `EnemyLines` layout, plane-walk section resolution, triangle height queries, and camera-shot relocation.
- [Collisions and proximity](systems/collisions-and-proximity.md): four-corner wall sweep, wall-slide projection, car-pair impulse/overlap resolution, and 15-pair proximity tracking.
- [Driver lines and recovery](systems/driver-lines-and-recovery.md): seven `EnemyLines` slots, fallback table, speed-scaled lookahead, passing rules, and recovery states.
- [Cameras](systems/cameras.md): `CameraSwitcher` player/replay/demo selection, `CourseCamera` four shot types, linear/curved paths, and chase-spring smoothing.

### Sound and moving pictures

- [Sound](systems/sound.md): 24-voice 44-byte allocator (`sound_voice.S`), distance/pan/priority scaling, 44,100-to-48,000 Hz pitch conversion, and SPU2 RPC batching.
- [Banks, sequencer, and stream](systems/banks-sequencer-and-stream.md): `INST`/`ENGN`/`SEQG` bank relocation, IOP sample upload, 16-track sequencer tempo/VLQ stepping, and `RACE.PCM` CD streaming.
- [Movie player](systems/movie-player.md): `tmpMpeg` `0xc1ec80`-byte arena, dual EE threads, 32-sector `CdvdStream` reads, `ReadBuf` demux, and 512-byte IOP audio transfers.
- [MPEG and IPU](systems/mpeg-and-ipu.md): 256-block `ViBuf` DMA ring, IPU channels 3 and 4, scratchpad prediction buffers, reference-frame layout, and macroblock pipeline.
- [Movie display](systems/movie-display.md): `g_mpegVoBuf` five-picture queue, foreground `displayMpegPath3` VBlank/GIF field scheduling, and background `displayMpegPath2` 40×14 menu uploads.

## Executable sections and linker symbols

For binary and disc SHA-256 digests see [README.md](../README.md); for compiler recipes and flags see
[building.md](building.md). [glossary.md](glossary.md) catalogues all surviving original names and headers.

- **Entry point:** `_start` at `0x00200008`
- **SDK version tags:** `PsIIlibgraph14`, `PsIIlibpad  143`, `PsIIlibcdvd 144`, `PsIIlibmpeg 14`, `PsIIlibipu  14`, and
  `PsIIlibkernl144` ([findings.md](findings.md))
- **Linker symbols:** `_gp = 0x002ba3f0`, `_fbss = 0x002b2f80`, `_end = end = 0x006f0e54`, `_stack = 0x01f00000`,
  `_stack_size = 0x00100000`, `_heap_size = 0xffffffff`

| Section | Range | Size (B) | Content |
| --- | --- | ---: | --- |
| `.text` | `0x00200000`–`0x0026627c` | 418,428 | 2,269 routines plus 4,096 bytes of zero alignment fill |
| `.reginfo` | `0x0026627c`–`0x00266294` | 24 | Register mask and `$gp` value (non-alloc) |
| `.data` | `0x00266300`–`0x002a1460` | 242,016 | Initialized data with folded `.eh_frame` (123 CIEs: 116 game, 7 runtime), `.ctors`, and `.dtors` |
| `.rodata` | `0x002a1480`–`0x002b18a0` | 66,592 | Strings, RTTI type names, virtual tables, constant tables, jump tables |
| `.rdata` | `0x002b1900`–`0x002b1ae8` | 488 | VU0 microcode (`src/graphics/pgl/vu0_microcode.vsm`, 61 8-byte instruction pairs) |
| `.gcc_except_table` | `0x002b1b00`–`0x002b2384` | 2,180 | C++ exception unwinding tables |
| `.lit4` | `0x002b2400`–`0x002b2690` | 656 | `$gp`-addressed single-precision float literals |
| `.sdata` | `0x002b2700`–`0x002b2f28` | 2,088 | `$gp`-addressed small initialized data |
| `.sbss` | `0x002b2f80`–`0x002b3084` | 260 | `$gp`-addressed small uninitialized data and base-class RTTI descriptors |
| `.bss` | `0x002b3100`–`0x006f0e54` | 4,447,572 | Uninitialized storage, including the two 2 MiB DMA packet buffers |

There is no dedicated section for VU1 microcode. `gVu1Microcode` (9,176 bytes, 1,147 instruction pairs, authored in
`src/graphics/pgl/vu1_microcode.vsm`) is assembled and LCG-scrambled into `.data` (`src/graphics/pgl/pglu_textures.c`)
and decoded by `pglInit()` ([the renderer](systems/renderer.md)).

## Code layout

The executable links 259 domain, SDK, and library translation units (zero synthetic `src/data/` files). Every section preserves link order.

| Range | Flags | Units | Content |
| --- | --- | ---: | --- |
| `0x00200000`–`0x002000c0` | `-mabi=eabi` | 1 | `src/app/crt0.S` |
| `0x002000c0`–`0x00200128` | `-O1 -G8` | 1 | `src/lib/libgcc/crtbegin.c` (`.eh_frame` registration) |
| `0x00200128`–`0x00201178` | `-O2 -G8` | 5 | **Boot and frame loop:** `main.cpp`, `opening_image.cpp`, `dma_buffers.cpp`, `game_object.cpp`, `sound_banks.cpp` |
| `0x00201178`–`0x00213034` | `-O2 -G8` | 20 | **Menu and attract movie:** `top_menu.cpp`, `taiken_sequence.cpp`, `menu_range.cpp`, menu widget units, `showroom.cpp`, `menu_movie.cpp`, `menu_object.cpp`, `menu_script.cpp`, `menu_stub.cpp`, `attract_movie.cpp` |
| `0x00213038`–`0x00219878` | `-O2 -G8` | 15 | **Race presentation:** `race_base.cpp`, `race_festival.cpp`, `entry_list.cpp`, `race_entry.cpp`, `entry_sound.cpp`, `entry_factory.cpp`, `race_input.cpp`, `race_pause.cpp`, `course_loader.cpp`, `course_surface.cpp`, `texture_pool.cpp`, `course_background.cpp`, `background_quad.cpp`, `race_display.cpp`, `race_hud.cpp` |
| `0x00219878`–`0x0022ec78` | `-O2 -G8` | 45 | **Simulation:** fixed-point math, car setup, AI lines, drivetrain, tyres, suspension, collisions, timing, and race step |
| `0x0022ec78`–`0x0022fd5c` | `-O2 -G8` | 7 | **Cameras:** `camera_base.cpp`, `race_camera.cpp`, `automobile_camera.cpp`, `course_camera.cpp`, `camera_switcher.cpp`, `simple_camera.cpp`, `menu_car_camera.cpp` |
| `0x0022fd60`–`0x00232250` | `-O2 -G8` | 5 | **Sound driver:** `sequencer.c`, `voice_update.c`, `sound_voice.S`, `sound_voice_params.cpp`, `bank_upload.c` |
| `0x00232250`–`0x0023552c` | `-O2 -G8` | 15 | **Input, files, display, and models:** `pad_manager.cpp`, `control.cpp`, `pad_port.cpp`, `font.cpp`, `unit_arena.cpp`, `volume_read.cpp`, `disc_read.cpp`, `volume_directory.cpp`, `display.cpp`, `background_surface.cpp`, `buffer_pool.cpp`, `car_model.cpp`, `model_submit.cpp`, `mesh_submit.cpp`, `material_callback.cpp` |
| `0x00235530`–`0x0023b548` | `-O2 -G8` | 7 | **Movie player and race particles:** `tmpmpeg.cpp`, `display_mpeg_path2.cpp`, `display_mpeg_path3.cpp`, `cdvd_stream.cpp`, `movie_demux.c`, `movie_audio_transfer.c`, `videodec.c` (tail holds race particles and lens flares) |
| `0x0023b710`–`0x00246464` | `-O2 -G8` | 34 | **Graphics library:** `pglu_sprites.c`, `pglu_textures.c`, 31 `pgl_*.c` units, and `pglu_vu0.S` |
| `0x00246468`–`0x00247a0c` | `-O2 -G8` | 4 | **Polyphony runtime (`pdistd`):** `allocator.cpp`, `print_format.cpp`, `sprintf.cpp`, `vsprintf.cpp` |
| `0x00247a10`–`0x0025225c` | `-O2 -G8` | 12 | **SDK 1.4.4 device libraries:** `libpad.c`, `cdvd_rpc.c`, `mpeg_stream.c`–`mpeg_picture.c`, `src/lib/libmpeg/mm.s`, `libipu.c`, `sound_rpc.c`, `sound_command.c` |
| `0x00252260`–`0x00253f88` | `-O2 -G0` | 15 | **`libm`:** `fdlibm` single-precision math |
| `0x00253f88`–`0x00259dec` | `-O2 -G0` | 15 | **`libgcc`:** 64-bit integer, soft-float, exception unwinding, `operator new`/`delete`, and RTTI |
| `0x00259df0`–`0x00260534` | `-O2 -G0` | 37 | **`libc`:** `newlib` stdio, `malloc`/`dtoa`, reentrancy stubs, R5900 string/memory assembly, and two `libm` units |
| `0x00260540`–`0x00264e2c` | `-O2 -G0` | 8 | **SDK 1.4.4 kernel tail:** `src/lib/libkernl/klib.s`, `sif_cache.s`, `kernel_runtime.c`, `kernel_io.c`, `sif_command.c`, `sif_dispatch.c`, `sif_rpc.c`, `file_rpc.c` |
| `0x00264e30`–`0x0026627c` | `-O2 -G0` | 6 | Five remaining `libgcc` arithmetic units and `src/lib/libc/machine/strncpy.s` |

The 45 C++ simulation units partition by role:

- **Fixed-point arithmetic and curves:** `axis_q12.cpp`, `distance_approx.cpp`, `curve_table.cpp`, `curve_short.cpp`, `curve_pair.cpp` (core fixed-point helpers stand at the start of `car_setup.cpp`).
- **Specification conversion:** `model_setup.cpp`, `car_setup.cpp`, `engine_performance.cpp`, `transmission.cpp`, `gear_ratios.cpp`, `tire_dimensions.cpp`, `feedback_curve.cpp`, `vehicle_settings.cpp`, `vehicle_init.cpp`.
- **AI lines and driving aids:** `enemy_line.cpp`, `ai_line_control.cpp`, `ai_driver.cpp`, `steering_assist.cpp`, `gear_shift.cpp`, `wheel_slip.cpp`, `wheel_contact_gain.cpp`.
- **Forces, suspension, and motion:** `aero.cpp`, `engine_limits.cpp`, `differential.cpp`, `drivetrain.cpp`, `wheel_direction.cpp`, `tire_response.cpp`, `suspension.cpp`, `body_corners.cpp`, `wheel_offsets.cpp`, `wheel_magnitude.cpp`, `wheel_motion.cpp`, `suspension_motion.cpp`.
- **Feedback, collisions, and race step:** `steering_feedback.cpp`, `angle_step.cpp`, `car_proximity.cpp`, `course_sweep.cpp`, `collision_grid.cpp`, `collision_step.cpp`, `lap_time.cpp`, `race_gaps.cpp`, `race_order.cpp`, `race_timing.cpp`, `race_step.cpp`, and `vehicle_stubs.cpp` (four constant-zero rule queries).

## Data layout

Every initialized and zero-initialized data object lives in its owning translation unit; linker-ordered `SHN_COMMON`
symbols (all 69 RTTI descriptors, `errno`, `gPglContext`, and `gPglDisplay`) are placed directly by
the linker via `commons_order`, `common_clamp_align_to_size`, and `small_common_limit` declared under
`config/gt2000/`.

**`.data`** (interleaved with the folded `.eh_frame` tables):

| Start | Owner | Content |
| --- | --- | --- |
| `0x00266300` | linker (`[toolchain.owned_link.collect2]`) | Static constructor, destructor, and `.eh_frame` pointer tables |
| `0x002667a8` | `src/app/dma_buffers.cpp` | 16-byte `DmaPacketBuffers` (`g_dmaPacketBuffers`; the two 2 MiB backing buffers live in `.bss`) |
| `0x00266988` | `src/app/sound_banks.cpp` | Sound bank paths and state descriptors |
| `0x00266bc8` | `src/menu/top_menu.cpp` | `g_menuObjectHeap` (`pdistd::Allocator`) |
| `0x002693b8` | `src/menu/showroom.cpp` | `g_menuShowroom` (1,304 bytes) and showroom light vectors |
| `0x00269b48` | `src/menu/menu_movie.cpp` | `g_menuMovie` state |
| `0x00269e48` | `src/menu/menu_drawables.cpp` | `g_menuShapeDrawers` member-function descriptors |
| `0x0026a640` | `src/menu/menu_object.cpp` | `g_menuObjectRoot` (`gt2k_menu::ObjectRoot`) |
| `0x0026aa90` | `src/menu/menu_script.cpp` | `kMenuScriptHandlers` (24 × 8-byte member-function descriptors) |
| `0x0026af20` | `src/menu/menu_stub.cpp` | `g_menuRenderState` |
| `0x0026b1f0` | `src/race/course_loader.cpp` | `g_courseArena` (`UnitArena<64>`) |
| `0x0026b4f8` | `src/race/course_surface.cpp` | `g_mountCameras` camera-mount table |
| `0x0026c268` | `src/race/race_input.cpp` | `g_emptyRaceInputRecord` (12 zero bytes for exhausted replay reads) |
| `0x0026c708` | `src/race/race_pause.cpp` | Pause-menu geometry and text positions |
| `0x0026c890` | `src/race/race_festival.cpp` | Race scene lighting vectors |
| `0x0026ccf0` | `src/race/background_quad.cpp` | Environment-map face geometry (`include/race/environment_map_data.inc`) |
| `0x0026dbd0` | `src/hud/race_hud.cpp` | Tachometer face, position strip (`g_positionPixels`), and HUD vertices (`include/hud/race_hud_data.inc`) |
| `0x0028e108` | `src/physics/feedback_curve.cpp` | Environment surface, air, and wall constants |
| `0x0028e880` | `src/ai/enemy_line_names.cpp` | `g_courseLineNames` |
| `0x0028e8b8` | `src/ai/enemy_line.cpp` | `g_courseLineFallbackOrder` |
| `0x0028eb50` | `src/physics/steering_feedback.cpp` | Tire sound and smoke tables |
| `0x0028f000` | `src/physics/gear_ratios.cpp` | Gear spacing ratios |
| `0x0028f12c` | `src/physics/default_race_settings.cpp` | `g_defaultRaceSettings` (starts at `0x0028f130`, four bytes into the unit) |
| `0x0028f188` | `src/physics/vehicle_settings.cpp` | AI driver parameter presets |
| `0x0028f318` | `src/ai/ai_driver.cpp` | AI steering and pedal response tables |
| `0x002910c8` | `src/race/race_step.cpp` | `g_raceCarSpecs` (14 × 448 bytes), `g_sineTable`, and `g_cosineTable` (22,656 bytes total) |
| `0x00297408` | `src/sound/sequencer.c` | `g_soundVoiceState`, `g_sequencer`, and `g_soundSineTable` |
| `0x0029a500` | `src/sound/bank_upload.c`, `src/system/pad_manager.cpp` | SPU2 common mixer attributes (`g_soundCommonAttributes`) and controller manager state (`g_controllerManager`, `g_idleControl`) |
| `0x0029ab10` | `src/graphics/font.cpp` | `g_gameFont` |
| `0x0029b418` | `src/graphics/car_model.cpp` | `g_carColorCounts`, `g_carDefaultColors`, and brake-light emission |
| `0x0029b7f8` | `src/graphics/mesh_submit.cpp` | Reflection highlight diffuse colour |
| `0x0029bc28` | `src/movie/tmpmpeg.cpp` | `g_mpegVoBuf`, `g_mpegVideoDec`, and `g_mpegAudioDec` |
| `0x0029c630` | `src/graphics/pgl/pglu_textures.c`, `pgl_*.c`, `pglu_vu0.S` | `gPgluState`, encrypted `gVu1Microcode`, DMA channel pointers, Taylor sine coefficients, and GS register tables |
| `0x0029ef58` | `src/sdk/libpad/libpad.c`, `cdvd_rpc.c`, `mpeg_*.c`, `libipu.c`, `sound_rpc.c` | `libpad`, `libcdvd`, `libmpeg`, `libipu`, and sound/stream RPC client state |
| `0x002a0cd0` | `src/lib/libc/reent/impure.c` | `newlib` `_impure_ptr` state |
| `0x002a1430` | `src/sdk/libkernl/kernel_runtime.c` | `gLibkernlVersion` (`"PsIIlibkernl144"`) and `libkernl` runtime flags |

All `.data`, `.rodata`, `.lit4`, `.sdata`, `.sbss`, `.bss`, and `SHN_COMMON` storage, C++ virtual tables, RTTI type
descriptors and names, and global constructors live directly inside their owning C/C++ translation units, alongside
five standalone domain data/frame/microcode units (`src/ai/enemy_line_names.cpp`,
`src/physics/default_race_settings.cpp`, `src/system/pad_stick_response.cpp`, `src/system/allocator_frames.cpp`,
`src/graphics/pgl/vu0_microcode.vsm`). No synthetic `src/data/` files remain.

## Unit boundary evidence

- **C++ `.eh_frame` tables:** each C++ translation unit emits one CIE and one FDE range in `.data`, fixing exact start
  and end boundaries for 116 game units and 7 runtime units.
- **Runtime archives:** `newlib`, `libgcc`, `libm`, and `libkernl` boundaries match the object members of the period
  Sony EB-S8220 and Runtime Library archives.
- **Embedded filenames:** assertions and diagnostics name `tmpmpeg.cxx`, `videodec.c`, and `vsprintf.cxx`.
- **Inferred C and assembly seams:** unit boundaries inside the sound driver (`0x0022fd60`–`0x00232250`), movie player
  C units, PGL/PGLU (`0x0023785c`–`0x00246464`), and SDK device modules (`0x00247a10`–`0x0025225c`) follow call graphs,
  data placement order, and inter-unit alignment.

## Code lineage

Direct structural correspondences link the vehicle physics, `EnemyLines`, sector timing, and 24-voice sound allocator
(`sound_voice.S`) to the PlayStation release of *Gran Turismo 2* (1999); see [findings.md](findings.md) for the two
verified code-level matches.
