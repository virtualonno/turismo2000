# Turismo 2000

A matching decompilation and disassembly of **Gran Turismo 2000** (*グランツーリスモ2000*, Polyphony Digital / Sony Computer Entertainment) for PlayStation 2. This is the Japanese PlayStation Festival 2000 Taikenban from February 2000. The source rebuilds the demo’s Emotion Engine executable, `PAPX_902.03`, in C++, C, and R5900/VU0 assembly.

The full technical book and matching reference are published at [virtualonno.github.io/turismo2000](https://virtualonno.github.io/turismo2000/) ([read the book](https://virtualonno.github.io/turismo2000/book/program-map.html) · [single-page / print edition](https://virtualonno.github.io/turismo2000/book/complete.html)).

![Matching progress](https://github.com/virtualonno/turismo2000/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/turismo2000/blob/pages/assets/naming.png?raw=true)

## What matches

The 737,888-byte executable relinks **100% byte-exactly** from 379 source objects, including the linked Sony and GNU runtime code. The link uses 0 archive members and differs from the original by 0 bytes. All 2,269 routines, 103,583 instructions and 438 initialized data items match. The rebuilt and retail executables also agreed for all 180 steps of the `boot_title_japan` check. That comparison covers the boot trace, not a complete race.

- Disc serial: `PAPX-90203`
- Executable SHA-256: `c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949`

Matching proves the output bytes, not the original source text or every name. The disc archive, movies, streamed audio and IOP modules remain on the original media. See [Build and verification](docs/building.md) for the required inputs and period tools.

## Technical Book & Documentation

Read the full technical book online at [virtualonno.github.io/turismo2000](https://virtualonno.github.io/turismo2000/) ([start at the Program Map](https://virtualonno.github.io/turismo2000/book/program-map.html) or open the [single-page / print edition](https://virtualonno.github.io/turismo2000/book/complete.html)), or browse the 35 Markdown chapters directly in [`docs/`](docs/program-map.md). The book follows the frame thread from boot through the menu and race loops, with complete chapters covering the graphics, simulation, sound, and movie subsystems.

- [Program map](docs/program-map.md)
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
