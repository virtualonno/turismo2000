# Turismo 2000

A matching decompilation and disassembly of **Gran Turismo 2000** (*グランツーリスモ2000*, Polyphony Digital / Sony Computer Entertainment) for PlayStation 2. This is the Japanese PlayStation Festival 2000 Taikenban from February 2000. The source rebuilds all seven executable images on the disc — the Emotion Engine main executable (`PAPX_902.03`), Polyphony Digital’s custom IOP CD audio streaming module (`CDSTREAM.IRX`), and all five Sony SDK 1.4.4 IOP drivers (`SIO2MAN.IRX`, `PADMAN.IRX`, `LIBSD.IRX`, `SDRDRV.IRX`, and `RSPU2DRV.IRX`) — in C++, C, and R5900/VU0 assembly.

The full technical book and matching reference are published at [virtualonno.github.io/turismo2000](https://virtualonno.github.io/turismo2000/) ([read the book](https://virtualonno.github.io/turismo2000/book/program-map.html) · [single-page / print edition](https://virtualonno.github.io/turismo2000/book/complete.html)).

![Matching progress](https://github.com/virtualonno/turismo2000/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/turismo2000/blob/pages/assets/naming.png?raw=true)

## Source composition and verification

| Measure | Result |
| --- | --- |
| Compiled C/C++ source units | `482/497` (`97.0%`): 118 EE `.c`, 238 IOP `.c` across all six `.IRX` modules, 6 `.cc`, 120 `.cpp` |
| Retained game `.S` units | `3/497`: `src/app/crt0.S`, `src/sound/sound_voice.S`, `src/graphics/pgl/pglu_vu0.S` |
| Standard-library/runtime `.s` units | `11/497`: 8 `libc`, 2 `libkernl`, 1 `libmpeg` unit (`0` IOP `.s` units) |
| VU microcode assembly (`.vsm`) | `1/497` linked unit (`src/graphics/pgl/vu0_microcode.vsm`, 61 pairs) + `src/graphics/pgl/vu1_microcode.vsm` (1,147 pairs, assembled into generated `vu1_microcode_data.inc`); synthetic `src/data/` files: `0` |
| Hardware intrinsic boundary | `include/system/ee_vu0.h`, `include/system/ee_fpu.h` (including `cvt.w.s` helpers), `include/system/ee_cpu.h`, and `include/system/ee_mmi.h`; `1` owner-reviewed `%F` inline-assembly block in `src/system/print_format.cpp` documented in [Assembly](docs/assembly.md) (`0` unwrapped hardware, IOP, or linker-alias `__asm__` lines in C/C++ units) |

All seven disc executables (954,078 bytes across 2,945 routines) relink **100% byte-exactly** from source (`0` archive members, `0` differing bytes): `PAPX_902.03` (737,888 bytes from 259 EE objects), `CDSTREAM.IRX` (5,945 bytes, 1 IOP object), `SIO2MAN.IRX` (8,317 bytes, 1 IOP object), `LIBSD.IRX` (23,037 bytes, 17 IOP objects), `PADMAN.IRX` (39,429 bytes, 14 IOP objects), `SDRDRV.IRX` (6,201 bytes, 4 IOP objects), and `RSPU2DRV.IRX` (133,261 bytes, 201 IOP objects). A 256-byte relocation shift check passes on all seven executables with all relocations resolved. The rebuilt and retail `PAPX_902.03` executables also agree across both runtime lockstep scenarios (`2/2` equal, `1,489` steps, `1,207 / 2,269` live EE routines exercised across `8/8` disc files): `497` frames of `boot_title_japan` (cold boot to the title screen) and `992` frames of `tokyo_race_3d_japan` (cold boot through menus into live Tokyo R246 3D racing with acceleration, analog steering sweeps, braking, and active 3D rendering; a full multi-lap finish and standalone IOP emulation parity remain outside this suite).

- Disc serial: `PAPX-90203`
- `PAPX_902.03` SHA-256: `c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949`
- `CDSTREAM.IRX` SHA-256: `7331d5442d93c40f6b230c572cc7070d18bbd12b3ff5b2ec433b2011f375c917`
- `SIO2MAN.IRX` SHA-256: `20817a0c28152d0339eb1ba9e6fefc369c8a1933ec57dfae27bf8cdfaf86ea72`
- `LIBSD.IRX` SHA-256: `9a2a3e969541cb38c60ab0c92a407e78528e214d26cb4d8fad76abc2a624c8b4`
- `PADMAN.IRX` SHA-256: `26994f512c4d4cd5e458a4d15dd672191ccc5f4735ead5891542252a3de72eb3`
- `SDRDRV.IRX` SHA-256: `6c43b8eaf0dcb706847968b8200aeda4e71dc38ae56f91e9b36498c1ba69695d`
- `RSPU2DRV.IRX` SHA-256: `774bcaf9bc6cca6712310363a7de63be31eed1ef120cb1a8ebc9e88aaebd58f2`

The EE game source is organized by domain under `src/app/`, `src/menu/`, `src/race/`, `src/hud/`, `src/physics/`, `src/ai/`, `src/camera/`, `src/sound/`, `src/movie/`, `src/graphics/`, and `src/system/`, with reconstructed Sony EE SDK 1.4.4 C modules under `src/sdk/` and upstream GNU/Sony runtime code under `src/lib/`. All six IOP modules live under `src/iop/` (`src/iop/cdstream/` for Polyphony Digital’s custom CD streamer and `src/iop/sdk/{sio2man,libsd,padman,sdrdrv,rspu2drv,libsnd2,libspu2}/` for the five Sony SDK 1.4.4 drivers) against clean-room headers in `include/iop/`. Target-specific EE hardware intrinsics (including the 41 `cvt.w.s` float-to-integer conversions) stay in `include/system/ee_vu0.h`, `include/system/ee_fpu.h`, `include/system/ee_cpu.h`, and `include/system/ee_mmi.h`, leaving `src/system/print_format.cpp`’s single owner-reviewed `%F` widening block as the only `__asm__` statement in C/C++ source (documented with binary witnesses in [Assembly](docs/assembly.md)).

Matching proves the output bytes, not the original source text or every name. The disc archive (`GT2K.VOL`), MPEG-2 `.PSS` movies, streamed race audio (`RACE.PCM`), and Sony’s IOP ROM replacement image (`IOPRP144.IMG`) remain on the original media. Run `sh build.sh --help` (and see [Build and verification](docs/building.md) and `config/gt2000/`) for standalone reproduction using the required period tools and external Sony SDK headers, and [Assembly](docs/assembly.md) for the provenance class and binary witness of every assembly unit. `.github/workflows/verify.yml` publishes the committed objdiff match report from verified local builds without compiling in CI.

## Technical Book & Documentation

Read the full technical book online at [virtualonno.github.io/turismo2000](https://virtualonno.github.io/turismo2000/) ([start at the Program Map](https://virtualonno.github.io/turismo2000/book/program-map.html) or open the [single-page / print edition](https://virtualonno.github.io/turismo2000/book/complete.html)), or browse the Markdown chapters directly in [`docs/`](docs/program-map.md). The book follows the frame thread from boot through the menu and race loops, with complete chapters covering the graphics, simulation, sound, and movie subsystems.

- [Program map](docs/program-map.md)
- [Executables and IOP drivers](docs/history.md)
- [Build and verification](docs/building.md)
- [File formats](docs/formats.md)
- [Glossary](docs/glossary.md)
- [Preservation findings](docs/findings.md)
- [Names and evidence](docs/names.md)
- [Assembly](docs/assembly.md)
- [Compiler constructs](docs/kept-constructs.md)

### Subsystem chapters

- [Banks, sequencer, and stream](docs/systems/banks-sequencer-and-stream.md)
- [Body motion and feedback](docs/systems/body-motion-and-feedback.md)
- [Boot and memory](docs/systems/boot-and-memory.md)
- [Cameras](docs/systems/cameras.md)
- [Car setup](docs/systems/car-setup.md)
- [Collisions and proximity](docs/systems/collisions-and-proximity.md)
- [Controllers](docs/systems/controllers.md)
- [Course and surface](docs/systems/course-and-surface.md)
- [Disc and volume](docs/systems/disc-and-volume.md)
- [Display and DMA](docs/systems/display.md)
- [Driver lines and recovery](docs/systems/driver-lines-and-recovery.md)
- [Drivetrain and grip](docs/systems/drivetrain-and-grip.md)
- [Festival and replay](docs/systems/festival-and-replay.md)
- [IOP and RPC](docs/systems/iop-and-rpc.md)
- [Menu flow](docs/systems/menu-flow.md)
- [Menu objects and scripts](docs/systems/menu-objects-and-scripts.md)
- [Meshes and reflections](docs/systems/meshes-and-reflections.md)
- [Movie display](docs/systems/movie-display.md)
- [Movie player](docs/systems/movie-player.md)
- [MPEG and IPU](docs/systems/mpeg-and-ipu.md)
- [Race effects](docs/systems/race-effects.md)
- [Race HUD](docs/systems/race-hud.md)
- [The renderer](docs/systems/renderer.md)
- [Showroom](docs/systems/showroom.md)
- [Sound](docs/systems/sound.md)
- [Text and formatting](docs/systems/text-and-formatting.md)
- [Timing and order](docs/systems/timing-and-order.md)

## Licence

Original software: **Gran Turismo 2000** © 2000 Sony Computer Entertainment, developed by Polyphony Digital. No retail disc images, executables, Sony SDK archives, or compiler binaries are in this repository; original software and Sony's PlayStation SDK remain their respective owners'.

The material authored here (reconstructed source text, names, comments, documentation, and build configuration) is licensed under both the Viral Public License ([LICENSE-VPL](LICENSE-VPL)) and the Source Seppuku License ([LICENSE-SSL](LICENSE-SSL)). That grant covers only what is authored here; the original software and Sony's PlayStation SDK remain their respective owners'.
