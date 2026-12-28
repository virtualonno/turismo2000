# Glossary and naming rules

Vocabulary index, surviving original identifiers in `PAPX_902.03`, naming rules for descriptive symbols, and the
complete `include/` header catalogue. See [names.md](names.md) for provenance and symbol-hash constraints, and
[program-map.md](program-map.md) for the memory map and subsystem index.

Names follow a three-step priority:

1. **Image strings and published libraries:** RTTI class names, diagnostic routine/file strings, and Sony SDK 1.4.4,
   `newlib`, `fdlibm`, and `libgcc` archive symbols remain verbatim.
2. **Product lineage:** simulation, AI path, and sound-driver components descended from *Gran Turismo 2* reuse those
   established domain terms where behaviour matches.
3. **Observed behaviour:** all other identifiers describe verified runtime role and data layout.

## 1. Program parts in link order

| Part | `.text` range | Code units | Identifier prefixes |
| --- | --- | ---: | --- |
| Start and frame loop | `0x00200000`–`0x00201178` | 7 | `GameObject`, `OpeningImage`, `DmaPacketBuffers` |
| Menu | `0x00201178`–`0x00213034` | 20 | `gt2k_menu::*`, `Menu*` |
| Race, course, and display | `0x00213038`–`0x00219878` | 15 | `Race*`, `Course*`, `EntrySound`, `UTexPool` |
| Simulation | `0x00219878`–`0x0022ec78` | 45 | `Car*`, `Wheel*`, `Tire*`, `Ai*`, `EnemyLine*`, `RaceSimulation` |
| Cameras | `0x0022ec78`–`0x0022fd5c` | 7 | `CameraBase` and derived classes |
| Sound driver | `0x0022fd60`–`0x00232250` | 5 | `Sound*`, `EngineSound*`, `Seq*` |
| Input, files, screen, and models | `0x00232250`–`0x0023552c` | 15 | `Control*`, `GameFont`, `AppDisplay`, `CarModel`, `Mesh*` |
| Movie player | `0x00235530`–`0x0023b548` | 7 | `tmpMpeg`, `displayMpeg*`, `CdvdStream`, `readBuf*`, `viBuf*`, `voBuf*`, `videoDec*`, `audioDec*` |
| Graphics library | `0x0023b710`–`0x00246464` | 34 | `pgl*`, `pglu*`, `__pgl*`, `Pgl*`, `Pglu*` |
| Polyphony runtime | `0x00246468`–`0x00247a0c` | 4 | `pdistd::*` |
| SDK device libraries | `0x00247a10`–`0x0025225c` | 12 | `scePad*`, `sceCd*`, `sceMpeg*`, `sceIpu*`, `sceSpu2*` |
| `libm`, `libgcc`, and `libc` | `0x00252260`–`0x00260534` | 67 | Upstream library names |
| SDK kernel tail | `0x00260540`–`0x00264e2c` | 10 | `sceSif*`, EE kernel syscalls |
| Tail `libgcc` and `strncpy` | `0x00264e30`–`0x0026627c` | 6 | Upstream library names |

## 2. Surviving original names

### 2.1 Classes from C++ RTTI (69 total)

Fifty-three classes belong to the game (`src/`):

| Class | Unit | Role |
| --- | --- | --- |
| `GameObject` | `game_object.cpp` | Active frame-thread client (opening image, menu, or race) |
| `OpeningImage` | `opening_image.cpp` | Fade-in/fade-out splash image client |
| `gt2k_menu::Object`, `ObjectRoot` | `menu_object.cpp` | Menu scene-tree node and root container |
| `gt2k_menu::TopMenu` | `top_menu.cpp` | Menu `GameObject` wrapper |
| `gt2k_menu::TaikenSequence` | `taiken_sequence.cpp` | Menu screen sequence from title through vibration select |
| `gt2k_menu::TexBegin`, `TexEnd` | `taiken_sequence.cpp` | Menu texture upload and release sentinels |
| `gt2k_menu::Drawable` | `menu_drawables.cpp` | Positioned, coloured, scripted menu element |
| `gt2k_menu::Transitive<1>`, `Transitive<2>` | `taiken_sequence.cpp` | Drawable owning one or two `ScriptTrack` instances |
| `gt2k_menu::Rectangle<1>`, `Image<1>`, `Image<2>` | `taiken_sequence.cpp` | Rectangle and textured-image drawables |
| `gt2k_menu::SideRuler` | `side_ruler.cpp` | Scrolling option ruler alongside menu choices |
| `gt2k_menu::RulerUnit` | `ruler_unit.cpp` | Image row inside a ruler |
| `gt2k_menu::RulerMpeg` | `ruler_mpeg.cpp` | Movie row inside a ruler |
| `gt2k_menu::SelectColorUnit` | `select_color_unit.cpp` | Car colour swatch row |
| `gt2k_menu::Model` | `menu_model.cpp` | Showroom car drawable |
| `gt2k_menu::CameraMan` | `camera_man.cpp` | Showroom camera controller object |
| `gt2k_menu::PeakLight` | `peak_light.cpp` | Light-disc menu accent |
| `gt2k_menu::MpegImage` | `mpeg_image.cpp` | Full-frame background movie drawable |
| `gt2k_menu::Blur2D` | `blur_2d.cpp` | 2D feedback-blur drawable |
| `gt2k_menu::Timer` | `menu_timer.cpp` | Countdown callback node |
| `RaceBase` | `race_base.cpp` | Race `GameObject` base class |
| `RacePS2Festival`, `RacePS2FestivalEntry` | `race_festival.cpp` | Demo race controller and six-entry container |
| `DynamicEnvmapCamera` | `race_festival.cpp` | Reflection-capture camera centered on focus car |
| `RaceDisplay` | `race_display.cpp` | Player HUD overlay wrapper |
| `RacePause` | `race_pause.cpp` | Pause menu overlay |
| `RaceEntryBase`, `RaceEntryCar` | `race_entry.cpp` | Race participant list and per-car presentation state |
| `RaceInput` | `race_input.cpp` | Player controller reader, recorder, and replay source |
| `CameraBase`, `RaceCameraBase` | `camera_base.cpp`, `race_camera.cpp` | Base camera interfaces |
| `AutomobileCamera`, `CourseCamera` | `automobile_camera.cpp`, `course_camera.cpp` | Car-mounted chase/bumper camera and trackside shot camera |
| `CameraSwitcher` | `camera_switcher.cpp` | Race view selector across player, replay, and demo modes |
| `SimpleCameraBase`, `MenuCarCamera` | `simple_camera.cpp`, `menu_car_camera.cpp` | Frustum camera and orbiting showroom camera |
| `Control` | `control.cpp` | Per-consumer controller view |
| `ControlDevicePort`, `ControlManagerClass::PSPort` | `pad_port.cpp` | Abstract controller port and PS2 DualShock port |
| `_UnitArenaBase`, `UnitArena<64>` | `unit_arena.cpp`, `course_loader.cpp` | Fixed-size block arena and 64-byte-aligned course pool |
| `MaterialCallback`, `CarModelMaterialCallback` | `material_callback.cpp`, `car_model.cpp` | Mesh strip texture/material binders |
| `displayMpeg` | `include/movie/movie_player.h` | Movie output interface |
| `displayMpegPath2`, `displayMpegPath3` | `display_mpeg_path2.cpp`, `display_mpeg_path3.cpp` | Background menu movie output and foreground GIF-path output |
| `pdistd::Allocator` | `allocator.cpp` | Doubly-linked best-fit/first-fit memory allocator |
| `pdistd::PrintFormatTargetBase` | `print_format.cpp` | Character output sink for `formatToTarget()` |
| `PrintTarget` (unnamed namespace) | `vsprintf.cpp` | String-buffer character sink |

The remaining 16 RTTI classes belong to `src/lib/libgcc/`: `exception`, `bad_exception`, `bad_alloc`, `type_info`,
`bad_cast`, `bad_typeid`, `__user_type_info`, `__si_type_info`, `__class_type_info`, `__pointer_type_info`,
`__attr_type_info`, `__builtin_type_info`, `__func_type_info`, `__ptmf_type_info`, `__ptmd_type_info`, and
`__array_type_info`.

### 2.2 Routines and filenames from embedded strings

Diagnostic strings preserve 42 `pgl`/`pglu` routine names (`pglInit`, `pglDisplayMode`, `pglDisplayMask`, `pglDMABuffer`,
`pglNewFrame`, `pglEndFrame`, `pglExecute`, `pglFinish`, `pglPath`, `__pglDMASync`, `__pglComputeDisplayPtr`,
`pglEnable`, `pglDisable`, `pglCullFace`, `pglShadeModel`, `pglDepthBuffer`, `pglDepthFunc`, `pglAlphaFunc`,
`pglDestinationAlphaFunc`, `pglField`, `pglAccum`, `pglScanMask`, `pglTexImage`, `pglTexParameter`, `pglTexRegion`,
`pglClutLoad`, `__pglSetWritePixelsPacket`, `pgluMapTexFile`, `pgluRemapTextures`, `pglMatrixMode`, `pglPushMatrix`,
`pglPopMatrix`, `pglAppendPacket`, `pglAllocatePacket`, `pglAppendGIFPacket`, `pglMaterial`, `pglLightfv`,
`pglLightModelfv`, `pglTriangleStrip`, `pgluCallTstrip`, `__pglUnpackFlush`, `__pglShading`), plus `__cdsinit`,
`__cdstart`, `__cdstop`, `CdvdStream`, `sendToIOP2area`, and `tmpMpeg::fini`. Three source filenames survive in
assertions and RTTI: `tmpmpeg.cxx`, `videodec.c`, and `vsprintf.cxx`.

## 3. Rules for descriptive names

| Kind | Rule | Examples |
| --- | --- | --- |
| Classes and records | `PascalCase`, prefixed by subsystem to avoid cross-subsystem collisions | `CarState`, `MenuScriptCommand`, `PglLight` |
| Game functions | `camelCase`, starting with a verb | `updateRacePositions`, `findVolumeFile` |
| Graphics library functions | `pgl`/`pglu` + `PascalCase`, matching OpenGL names where identical | `pgluLoadIdentity`, `pgluDrawFlare` |
| Movie decoder functions | Sony sample-player naming (`viBuf*`, `voBuf*`, `readBuf*`, `audioDec*`) | `viBufCreate`, `voBufGetData` |
| Library functions | Sony SDK, GNU, `newlib`, or `fdlibm` archive spellings | `sceMpegGetPicture`, `_malloc_r` |
| Members and locals | `camelCase`; document unverified spans as explicit byte ranges rather than encoding byte offsets into identifiers | `linePosition` |
| Constants and macros | `UPPER_CASE` with subsystem prefix (`PascalCase` permitted for class enums) | `PGL_DIRTY_FRAME`, `LINE_ATTACK`, `tmpMpeg::Stop` |
| Globals | `g_camelCase` (game), `gPascalCase` (PGL, movie, SDK), `kPascalCase` (library constants) | `g_raceCarSpecs`, `gPglContext`, `kPowersOfTen` |
| Strings and literals | `k*` for named constant tables; plain float literals emit directly into `.lit4` | `kEngineSoundPaths`, `0.016666666f` |
| Data-unit containers | Aggregate structs matching contiguous section layout live in owning units; alignment gaps use explicit `aligned(...)` attributes | `g_raceCarSpecs`, `kSmokeTexture` |

Preferred canonical vocabulary across descriptive identifiers: `buffer` (except `ViBuf`/`VoBuf`/`ReadBuf`), `position`
(except `sceCdPosToInt`), `texture` (except `Tex*`/`pglTex*`/`UTexPool`), `prev` for list links vs `previous` for
prior-frame state, `src`/`dst`, `index`, `command`, `control`, `direction`, `message`, `object`, and `param`.

## 4. Domain terms

### Race and simulation

- **entry / vehicle / car:** `RaceEntryCar` owns presentation (model, camera, sound); `RaceVehicle` owns full
  simulation context; `CarState` holds moving dynamics inside `RaceVehicle`.
- **spec / physics:** `CarSpec` stores raw datasheet values; `buildCarPhysicsFromSpec()` converts them into `CarPhysics`.
- **step:** one 1/60 s (`FRAME_RATE = 60`, `FRAME_TIME = 1092` Q16 s) simulation tick executed per unpaused race update
  when neither `finished` nor the exact `L2 + Select` freeze chord (`0x0101`) short-circuits `RacePS2Festival::update()`.
- **clock:** 3,000 units per second (`CLOCK_STEP = 50` per step; dividing by 3 converts to milliseconds).
- **section / line / segment / sector:** `CourseSection` spans between adjacent track planes; `EnemyLine` is one of
  seven AI paths; a segment connects adjacent line points; `RACE_SECTORS` divides a lap into four timed sectors.
- **Q12 / Q16 / angles / coordinates:** Q12 uses 4,096 = 1.0 (metres, tonnes, kN, or full turn of 360 degrees); Q16
  uses 65,536 = 1.0 (course line distance and time steps). Simulation coordinates place `(x, y)` on the ground with `+z`
  up; course and renderer coordinates use `+y` up and `z = -carY`.

### Menu, renderer, and sound

- **object / drawable / script / track:** `Object` is a menu tree node; `Drawable` adds screen quad and colour state;
  `ScriptTrack` steps through 48-byte `MenuScriptCommand` entries.
- **path / packet / surface:** PGL path 0 (`PGL_VIF_PATH`) feeds VIF1/VU1 (GS context 1); path 1 (`PGL_GIF_PATH`) feeds
  GIF (GS context 2). Movie display classes (`displayMpegPath2`, `displayMpegPath3`) instead use hardware GIF path
  numbers. `PglPacket` is one 16-byte quadword. `BackgroundSurface` owns a rectangular GS buffer.
- **word / block / page / allocator run:** GS memory counts in 32-bit words, 64-word blocks, and 2,048-word hardware
  pages; `AppDisplay::allocateTextureMemory()` separately partitions the 1,048,576 GS words into 32 allocator runs of
  `0x8000` (32,768) words each.
- **voice / handle / priority:** one of 24 `SoundVoice` slots (44 bytes each); owners keep a `signed char` handle set
  to `-1` on voice theft or completion; smaller unsigned byte priority values preempt larger ones.

## 5. Header inventory (`include/`)

| Header | Declares |
| --- | --- |
| **Core, CPU, and build helpers** | |
| `c_library.h` | C library declarations used by game code |
| `ee_scalar.h` | 64-bit/128-bit scalar typedefs and float-bit casts |
| `ee_cpu.h` | R5900 COP0 status, interrupt, `sync`, `cache`, `pref`, and performance-counter inline helpers |
| `ee_fpu.h` | R5900 FPU `max.s`, `min.s`, `sqrt.s`, `rsqrt.s`, and float-bit transfer inline helpers |
| `ee_mmi.h` | R5900 128-bit multimedia integer inline helpers |
| `ee_vu0.h` | VU0 macro-mode vector and clip-test inline helpers |
| `ee_hw_regs.h` | EE MMIO register pointers, physical/uncached address macros, and interrupt IDs |
| `ee_kernel_calls.h` | Kernel thread/DMA/interrupt declarations for units without `<eekernel.h>` |
| `fixed_point.h` | Q12/Q16 multiply/divide helpers, angle macros, and curve interpolation |
| `vtable.h` | `VtableEntry` 8-byte GNU v2 records and `HeaderStrings` helpers |
| **Start, frame loop, and display** | |
| `game_object.h` | `GameObject`, `OpeningImage`, `MenuSettings`, frame-thread control |
| `app_display.h` | `AppDisplay`, `FrameBuffers`, `TransientTextureBuffers` |
| `background_surface.h` | `BackgroundSurface` GS surface descriptor |
| **Menu** | |
| `gt2k_menu.h` | `Object`, `ObjectRoot`, `TopMenu`, `MenuRenderState` |
| `menu_drawable.h` | `Drawable`, `ScriptTrack`, `Transitive`, `Rectangle`, `Image` |
| `menu_widgets.h` | `SideRuler`, `RulerUnit`, `RulerMpeg`, `SelectColorUnit`, `Model`, `CameraMan`, `PeakLight`, `MpegImage`, `Blur2D`, `Timer` |
| `menu_constructors.h` | Inline constructors for menu widgets |
| `taiken_sequence.h` | `TaikenSequence`, `MenuRange`, `TexBegin`, `TexEnd` |
| `menu_script.h` | `MenuScriptCommand`, `MenuScriptOpcode`, named fade scripts |
| `menu_showroom.h` | `MenuShowroom` 3D menu car renderer |
| `menu_movie.h` | `MenuMovie` background movie uploader |
| **Race, course, effects, and cameras** | |
| `race.h` | `RaceBase`, `RaceContext`, `RaceEntryBase`, `RaceEntryCar` |
| `race_festival.h` | `RacePS2Festival`, `RacePS2FestivalEntry`, `DynamicEnvmapCamera`, `RaceDisplay`, `RacePause` |
| `race_hud.h` | HUD geometry, tachometer/position pixel tables, `drawRaceHud()` |
| `race_input.h` | `DriverInput`, `RaceInput`, recording helpers |
| `course.h` | `CourseData`, `CourseSection`, `CourseVector`, `CameraPath`, `CameraShot`, `RaceCourse` |
| `texture_pool.h` | `UTexPool` 256-entry tire-smoke pool |
| `particle_field.h` | `Particle`, `ParticleField`, `PgluFlare` |
| `camera.h` | `CameraBase`, `RaceCameraBase`, `AutomobileCamera`, `CourseCamera`, `CameraSwitcher`, `SimpleCameraBase`, `MenuCarCamera` |
| `mount_camera.h` | `MountCamera` preset camera mounts |
| **Simulation** | |
| `race_simulation.h` | `RaceSimulation`, `RaceSettings`, `GapScale`, timing/order/collision declarations |
| `car_spec.h` | `CarSpec`, `CarSpecGripCurve`, `CarSpecSuspension`, `AiDriverSpec` |
| `car_physics.h` | `CarPhysics`, `EngineCurve`, `CarTransmission`, `CarSuspension`, `CarTire`, `FRAME_RATE`, `FRAME_TIME` |
| `car_state.h` | `CarState`, `CarWheelState`, `WheelDrive`, `RaceVehicle` |
| `car_setup.h` | Spec-to-physics setup declarations |
| `car_simulation.h` | Per-step vehicle simulation declarations |
| `enemy_lines.h` | `EnemyLines`, `EnemyLine`, `EnemyLinePoint`, line slot constants |
| `environment.h` | `EnvironmentSettings`, surface/wall tables |
| `tire_feedback.h` | `TireFeedback` skid, smoke, and vibration state |
| **Sound** | |
| `sound_driver.h` | `SoundVoice`, `SoundVoiceState`, `SoundInstBank`, `EngineSoundBank`, `SeqBank`, `Sequence`, `SeqFadeState` |
| `entry_sound.h` | `EntrySound` per-car audio controller |
| `game_sound.h` | Menu/race music and bank initialization |
| `spu2_remote.h` | SPU2 remote RPC command constants and attribute structs |
| `cd_stream.h` | `CDSTREAM.IRX` RPC client declarations |
| **Input, files, font, and models** | |
| `control.h` | `Control`, `ControlDevicePort`, `ControlManagerClass`, button/analog enums |
| `game_font.h` | `FontFile`, `GameFont` |
| `volume.h` | `DISC_SECTOR_SIZE`, volume archive and disc-sector read declarations |
| `unit_arena.h` | `_UnitArenaBase`, `UnitArena<N>` |
| `mesh.h` | `Mesh`, `MeshPart`, `MeshCorner`, `CourseScene` |
| `car_model.h` | `CarModel`, `CarModelFile`, `CarModelMaterialCallback` |
| `material_callback.h` | `MaterialCallback` |
| **Movie player** | |
| `movie_player.h` | `tmpMpeg`, `displayMpeg`, `displayMpegPath2`, `displayMpegPath3` |
| `movie_decoder.h` | `ReadBuf`, `ViBuf`, `VideoDec`, `AudioHeader`, `AudioDec`, `VoBuf`, `VoTag` |
| `cdvd_stream.h` | `CdvdStream` |
| **Graphics library (PGL / PGLU)** | |
| `pgl.h`, `pglu.h` | Public PGL and PGLU APIs, `DmaPacketBuffers`, `PgluTstripList`, `PgluFont` |
| `pglu_texture.h` | `TexFile`, `TexImage`, `TexUpload`, `PgluMaterial` |
| `pgl_context.h` | `PglContext`, `PglPacket`, `PglDmaTag`, `PGL_ERROR`, packet-writing macros |
| `pgl_display_state.h` | `PglDisplayState` interrupt/channel state |
| `pgl_format.h` | `__format_output()` declaration for `pgluPrintf()` |
| **Polyphony runtime** | |
| `pdistd.h` | `pdistd::Allocator` |
| `print_format.h` | `pdistd::PrintFormatTargetBase`, `formatToTarget()` |
| **SDK internals** | |
| `pad_internal.h` | `libpad` RPC packets and state |
| `mpeg_decode.h` | `libmpeg` internal state, `MpegScratchBuffer`, `MpegPredictor`, `MpegRefImage` |
| `sif_internal.h` | `libkernl` SIF command/RPC packet layouts and uncached helpers |
| **IOP driver headers (`include/iop/`)** | |
| `iop/kernel.h` | IOP `u_char`/`u_short`/`u_int`/`u_long`, `ThreadParam`, `BootMode`, `INUM`, thread/memory/interrupt calls |
| `iop/libcdvd.h` | IOP `cdvdman` read mode, file record, and `sceCd*` declarations |
| `iop/libsd.h` | IOP `libsd` volume/block-transfer constants and `sceSd*` declarations |
| `iop/sif.h` | IOP `sifman` init and check declarations |
| `iop/sifrpc.h` | IOP `sifcmd` `sceSifClientData`, `sceSifServeData`, `sceSifQueueData`, and RPC server/client calls |
| `iop/string.h` | IOP `sysclib` `memset()` declaration |
