# Building and toolchain

*Gran Turismo 2000 (Japan) (Taikenban)* ships seven executables on retail demo disc `PAPX-90203` (CD-ROM track `.bin`
SHA-256 `65bf3f91d091652a19a041f87a752e935ca39a5f2f3bdcc0feb68644194c1e50`): the PlayStation 2 Emotion Engine ELF32
executable (`PAPX_902.03`, 737,888 bytes) and six I/O Processor `ET_MIPS_IOP` drivers (`CDSTREAM.IRX`, `SIO2MAN.IRX`,
`LIBSD.IRX`, `PADMAN.IRX`, `SDRDRV.IRX`, and `RSPU2DRV.IRX`, totalling 216,190 bytes; see [history.md](history.md) for
every digest). No disc images, executables, Sony PlayStation 2 SDK archives or headers, or third-party compiler
binaries are committed in this repository. A standalone POSIX build script (`build.sh`) ships in the public repository
to compile, assemble, link, and SHA-256-verify all seven executables using reader-supplied toolchain binaries and SDK
headers (`EE_CC`, `EE_CXX`, `EE_AS`, `EE_LD`, `EE_STRIP`, `EE_KIT_HEADERS`, `EE_IOP_CC`, `EE_IOP_CPP`, `EE_IOP_CC1`,
`EE_IOP_AS`, and optional `EE_KIT_LIBS`; run `sh build.sh --help`); `.github/workflows/verify.yml` publishes the
committed objdiff match report exported from verified local builds without compiling proprietary SDK headers in CI.

## Required external inputs

Reproducing and verifying all seven executables requires five external inputs supplied by the reader:

1. Original `PAPX_902.03` and the six `.IRX` modules (`CDSTREAM.IRX`, `SIO2MAN.IRX`, `LIBSD.IRX`, `PADMAN.IRX`,
   `SDRDRV.IRX`, `RSPU2DRV.IRX`) extracted from the reader's `PAPX-90203` disc for full-image SHA-256 comparison.
2. Sony PlayStation 2 `EB-S8220` Release 0.5.0 Emotion Engine GNU C/C++ compiler (`ee-gcc 2.9-ee-990721`: `ee-cpp`,
   `cc1`, `cc1plus`) patched with the three 1999 Cygnus/Sony backend fixes documented below.
3. Pinned Sony Emotion Engine GNU assembler `ee-as 2.9-ee-991111-01`.
4. Sony PlayStation 2 Runtime Library 1.4.4 EE headers (`eekernel.h`, `eeregs.h`, `eetypes.h`, `libgraph.h`, `libpad.h`,
   `libcdvd.h`, `libmpeg.h`, `libipu.h`, `libsdr.h`, `librspu2.h`, `sif.h`, `sifrpc.h`, `sifdev.h`) plus standard
   `ee-gcc` / `newlib` C/C++ headers.
5. Sony PlayStation 2 IOP GNU C compiler `iop-gcc 2.8.1` (`mipsel-scei-elfl`: `iop-gcc`, `cpp`, `cc1`, `iop-as`) for
   building all six `.IRX` modules (all IOP headers needed by `src/iop/` live cleanly in `include/iop/`).

## Pinned compiler and 1999 backend fixes

All compiled EE C and C++ translation units target MIPS R5900 (`EABI64`, `ELF32-LSB`, `e_flags = 0x20924001`) using
`ee-gcc 2.9-ee-990721` with three documented 1999 Sony/Cygnus fixes:

1. **FDIV erratum workaround (`mips.md`):** Sony's four-hunk machine-description patch from `BLDGCC_E.TXT` inserting two
   `nop` instructions before affected `div.s`, `sqrt.s`, and `rsqrt.s` patterns while preserving July `990721`
   `float_to_si` library calls for C float-to-integer casts.
2. **16 September 1999 register-mode scan fix (GCC MIPS backend `mips.c`):** brackets the `mips_check_reg_mode` scan in
   `save_restore_insns` with `push_topmost_sequence` and `pop_topmost_sequence` (affects `initializeRaceSimulation()`,
   `pglApplyColorMaterial()`, and `pglMaterialfv()`).
3. **4 November 1999 reload fix (`reload1.c`):** updates `reload_reg_free_for_value_p` (affects `newlib`
   `src/lib/libc/stdio/vfprintf.c`).

## Per-domain compilation recipes

EE include search order places `include/` and `src/` ahead of the Sony EE/common SDK headers and `ee-gcc` / `newlib`
headers; IOP include search order uses `include/`, `include/iop/gcc/`, and the owning `src/iop/` module directories.
All 259 EE units and 238 IOP units link in the order summarized in [program-map.md](program-map.md) and
[history.md](history.md) and declared under `config/gt2000/`.

| Domain | Units | Compiler / tool | Flags | Per-unit exceptions |
| --- | ---: | --- | --- | --- |
| Game C++ (`src/{app,menu,race,hud,physics,ai,camera,sound,movie,graphics,system}/*.cpp`) | 120 | `ee-gcc 2.9-ee-990721` (`cc1plus`) | `-O2 -G8` | RTTI (`type_info`) and DWARF-2 `.eh_frame` enabled; GNU v2 8-byte non-thunk vtables (includes 4 standalone data/frame C++ units; `src/system/vsprintf.cpp` pins deterministic GCC 2.95 anonymous-namespace seeding `anon_seed = "aUbw41"` and `anon_source_path = "../../vsprintf.cxx"`). |
| Game, PGL, and SDK device C (`src/{sound,movie,graphics/pgl,sdk/{libpad,libmpeg,libipu,libsdr}}/*.c`) | 49 | `ee-gcc 2.9-ee-990721` (`cc1`) | `-O2 -G8` | Sound driver, movie player C, PGL/PGLU, `libpad.c`, `mpeg_*.c`, `libipu.c`, `sound_rpc.c`, `sound_command.c`. |
| SDK `libcdvd` and kernel tail C (`src/sdk/{libcdvd,libkernl}/*.c`) | 7 | `ee-gcc 2.9-ee-990721` (`cc1`) | `-O2 -G0` | `cdvd_rpc.c`, `kernel_runtime.c`, `kernel_io.c`, `sif_command.c`, `sif_dispatch.c`, `sif_rpc.c`, `file_rpc.c`. |
| C++ frame startup (`src/lib/libgcc/crtbegin.c`) | 1 | `ee-gcc 2.9-ee-990721` (`cc1`) | `-O1 -G8 -fno-omit-frame-pointer` | Registers `.eh_frame` tables before static constructors run. |
| Runtime C (`src/lib/libc/`, `libm/`, `libgcc/`) | 59 | `ee-gcc 2.9-ee-990721` (`cc1`) | `-O2 -G0` | `src/lib/libgcc/frame.c` adds `-fexceptions`; `src/lib/libc/stdlib/callocr.c` and `src/lib/libc/stdlib/dtoa.c` add `-g`; `src/lib/libm/ef_atan2.c` and `src/lib/libm/sf_atan.c` add `-fno-builtin`. |
| Runtime C++ (`src/lib/libgcc/*.cc`) | 6 | `ee-gcc 2.9-ee-990721` (`cc1plus`) | `-O2 -G0` | `exception.cc`, `new.cc`, `opnew.cc`, `opdel.cc`, `tinfo.cc`, `tinfo2.cc`. `tinfo.cc` and `exception.cc` add `-fkeep-inline-functions`. |
| Executable assembly (`*.S`, `src/lib/*/*.s`) | 14 | `ee-cpp` + `ee-as 2.9-ee-991111-01` | `-mabi=eabi` | 3 game units (`src/app/crt0.S`, `src/sound/sound_voice.S`, `src/graphics/pgl/pglu_vu0.S`) and 11 library units (`libc/machine`, `libkernl`, `libmpeg`). |
| VU microcode assembly (`*.vsm`) | 1 unit (+1 include) | VU0/VU1 microcode assembler (`EE_VU_AS`) | `vu0` / `vu1` | `src/graphics/pgl/vu0_microcode.vsm` (`.rdata`, 488 B) and `src/graphics/pgl/vu1_microcode.vsm` (9,176 B, LCG-scrambled into generated `vu1_microcode_data.inc`). |
| IOP CD streaming driver (`src/iop/cdstream/cdstream.c`) | 1 | `iop-gcc 2.8.1` (`cpp` + `cc1` + `iop-as`) | `-O0 -G0 -fno-pic -msoft-float -Wall -Werror` | `CDSTREAM.IRX`: MIPS I R3000A (`o32`), 0 exports, 9 import tables (24 functions, 246 relocations). |
| IOP SIO2 & controller drivers (`src/iop/sdk/{sio2man,padman}/`) | 15 | `iop-gcc 2.8.1` (`cpp` + `cc1` + `iop-as`) | `-O2 -g -G0 -fno-pic -mhard-float -Wall` | `SIO2MAN.IRX` (1 unit, 1 export, 5 imports, 358 relocs) and `PADMAN.IRX` (14 units, 1 export, 9 imports, 1,267 relocs). |
| IOP SPU2 sound library (`src/iop/sdk/libsd/`) | 17 | `iop-gcc 2.8.1` (`cpp` + `cc1` + `iop-as`) | `-O2 -G0 -fno-pic -mhard-float -Wall` | `LIBSD.IRX`: 1 export table (26 functions), 4 import tables, 686 relocations. |
| IOP sound remote driver (`src/iop/sdk/sdrdrv/`) | 4 | `iop-gcc 2.8.1` (`cpp` + `cc1` + `iop-as`) | `-O0 -G0 -fno-pic -mhard-float -Wall` | `SDRDRV.IRX`: 7 import tables, 206 relocations; small `SHN_COMMON` symbols (`<= 8` B) placed in `.sbss`. |
| IOP remote SPU2 & SEQ/VAB driver (`src/iop/sdk/{rspu2drv,libsnd2,libspu2}/`) | 201 | `iop-gcc 2.8.1` (`cpp` + `cc1` + `iop-as`) | `-O0` (3 `rspu2drv` units) / `-O2` (198 `libsnd2`/`libspu2` units), `-G0 -fno-pic -mhard-float -Wall` | `RSPU2DRV.IRX`: 8 import tables, 4,966 relocations; small `SHN_COMMON` symbols (`<= 8` B) placed in `.sbss` and large commons ordered in `.bss`. |

### Short loops and the pinned assembler

Compiler-emitted EE assembly must pass through the pinned Sony `ee-as 2.9-ee-991111-01` assembler rather than a generic
R5900 assembler. In `src/sdk/libsdr/sound_rpc.c`, the SIF bind failure branch enters a self-branch at `0x00251a2c`
preceded by five short-loop `nop` instructions at `0x00251a18`, followed by a counted retry loop with another five
`nop` instructions before its backward branch. Omitting the assembler's short-loop padding alters loop alignment,
shrinks the routine by 24 bytes, and shifts 193 subsequent symbols. Those `nop` instructions come from `ee-as`, not
from the C source.

## Linking and verification procedure

1. **Compile and assemble all 259 EE units** in the link order listed under `config/gt2000/` using the per-domain
   flags and exceptions above, feeding every compiler `.s` output through `ee-as 2.9-ee-991111-01 -mabi=eabi`.
2. **Link `PAPX_902.03` into one `RWX` `PT_LOAD` ELF32-LSB image** starting at `0x00200000` (segment alignment `0x1000`,
   zero fill word, stripped symbol table, entry `_start` at `0x00200008`), folding `.data`, `.eh_frame`, `.ctors`, and
   `.dtors` into `.data` with a 24-byte `.reginfo` gap after `.text`, followed by `.rodata`, `.rdata`,
   `.gcc_except_table`, `.lit4`, `.sdata`, `.sbss`, and `.bss` (each section aligned to 128 bytes;
   `.eh_frame`/`.ctors`/`.dtors` aligned to 4 bytes).
3. **Provide the exact EE linker symbols:** `_gp = 0x002ba3f0` (`.lit4` base `0x002b2400 + 0x7ff0`),
   `_stack = 0x01f00000`, `_stack_size = 0x00100000`, `_heap_size = 0xffffffff`, `_fbss = start(.sbss) = 0x002b2f80`,
   and `_end = end = end(.bss) = 0x006f0e54`. Units compiled with `-G8` emit `$gp`-relative loads for `.lit4`,
   `.sdata`, and `.sbss`; units compiled with `-G0` use `%hi`/`%lo`.
4. **Compile and link all 238 IOP C units into the six `ET_MIPS_IOP` `.IRX` modules** using `iop-gcc 2.8.1` and Sony's
   `iopfixup` layout with each module's declarative export and import tables, routing `<= 8`-byte `SHN_COMMON` symbols
   to `.sbss` (spanning `.iopmod` BSS size across the `.sbss`-to-`.bss` alignment gap) for `SDRDRV.IRX` and
   `RSPU2DRV.IRX`.
5. **Verify full-image identity across all seven executables:** confirm each rebuilt image matches its retail byte
   length and SHA-256 digest in [history.md](history.md) (`PAPX_902.03` 737,888 B, `CDSTREAM.IRX` 5,945 B,
   `SIO2MAN.IRX` 8,317 B, `LIBSD.IRX` 23,037 B, `PADMAN.IRX` 39,429 B, `SDRDRV.IRX` 6,201 B, and `RSPU2DRV.IRX`
   133,261 B) with `0` differing bytes, and passes the 256-byte relocation shift check.

## Runtime and SDK library layout (`src/lib/`)

| Directory | C / C++ units | Assembly units | Scope |
| --- | ---: | ---: | --- |
| `src/lib/libc/` | 28 | 8 | `newlib` stdio (`printf`, `vfprintf`, `fflush`), `malloc`/`calloc`/`dtoa`/`mprec`, reentrancy stubs, and 16-byte R5900 string/memory assembly. |
| `src/lib/libgcc/` | 21 | 0 | `crtbegin.c`, DWARF-2 `frame.c`, C++ `exception.cc`/`tinfo.cc`/`tinfo2.cc`/`new.cc`/`opnew.cc`/`opdel.cc`, and 64-bit integer/soft-float helpers. |
| `src/lib/libm/` | 17 | 0 | `fdlibm` single-precision math (`sf_sin`, `sf_cos`, `sf_atan`, `ef_atan2`, `wf_atan2`, `ef_rem_pio2`, `ef_sqrt`, `wf_sqrt`, `sf_floor`, `sf_scalbn`, `sf_copysign`). |
| `src/lib/libkernl/` | 0 | 2 | EE kernel syscall wrappers (`klib.s`) and SIF/cache primitives (`sif_cache.s`). |
| `src/lib/libmpeg/` | 0 | 1 | EE VU0/MMI MPEG macroblock motion-compensation and copy helpers (`mm.s`). |

Sony PlayStation 2 EE Runtime Library 1.4.4 C modules (`libpad`, `libcdvd`, `libmpeg`, `libipu`, `libsdr`, and
`libkernl` SIF/file/TTY wrappers) live under `src/sdk/`, and all six IOP `.IRX` modules (Polyphony Digital's
`CDSTREAM.IRX` and Sony SDK 1.4.4's `SIO2MAN.IRX`, `PADMAN.IRX`, `LIBSD.IRX`, `SDRDRV.IRX`, and `RSPU2DRV.IRX`) live
under `src/iop/`. See [program-map.md](program-map.md) for section bounds and [glossary.md](glossary.md) for the
complete `include/` header inventory.
