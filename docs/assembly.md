# Assembly

Compiled code in `PAPX_902.03` is reconstructed in C and C++. Sixteen `.s` files appear in the build: fourteen
executable R5900/VU0 assembly code units (three in `src/boot/` and eleven in `src/lib/`) and two data-only assembly
files in `src/data/`. Inside C and C++ translation units, inline assembly covers Emotion Engine hardware instructions
without C operators, 41 `cvt.w.s` float-to-integer conversions across 14 routines, and one 12-instruction `%F`
float-to-double widening block in `formatToTarget()`.

## Executable assembly units (14 units)

### Game assembly (`src/boot/`, 3 units)

| Unit | `.text` range | Role |
| --- | --- | --- |
| `src/boot/crt0.s` | `0x00200000`–`0x002000c0` | Program entry (`_start`), 16-byte `.sbss`/`.bss` clear, `SetupThread`/`SetupHeap` syscalls, `main()` invocation, `_exit`, `_root`. |
| `src/boot/sound_voice.s` | `0x00231b3c`–`0x00231ef8` | 24-voice allocator (`allocateSoundVoice()`) and voice parameter mutators (`detachVoiceHandle()`, `stopSoundVoice()`, `startSoundVoice()`, `setVoicePitch()`, `setVoicePriority()`, `setVoiceVolume()`). |
| `src/boot/pglu_vu0.s` | `0x0024555c`–`0x00245c18` | VU0 persistent matrix stack (`vf28`–`vf31`), degree trigonometry (`pgluSinCosDegrees()`), transforms, and reflection texture coordinates. |

`src/boot/sound_voice.s` shares the instruction sequence and register allocation of the PlayStation *Gran Turismo 2*
resident voice allocator and voice control routines, differing in record stride (44 bytes per `SoundVoice` instead of
40 bytes, computed via `(4i + i) * 8 + 4i` in `$at`) while keeping PlayStation load-delay `nop` slots ([findings.md](findings.md)).

`src/boot/pglu_vu0.s` exhibits hand-written conventions never emitted by `ee-gcc`:

- `pgluSinCosDegrees()` returns sine and cosine in VU0 registers, and the active 4×4 matrix persists in `vf28`–`vf31`
  across calls.
- `pgluMultMatrix()` (`0x002457dc`) branches into the middle of `pgluMultiplyVuMatrix()` (`0x002457c4`), and
  `pgluTransformVector()` (`0x00245a20`) branches backward into shared setup before its own entry point.
- `pgluScaleInverseY()` (`0x0024589c`) falls directly through into `pgluScale()` (`0x002458b0`).
- `pgluTransformReflectionTexCoords()` loops with trapping `addi` rather than the compiler's `addiu`.

### Library assembly (`src/lib/`, 11 units)

| Directory | Units | Role |
| --- | --- | --- |
| `src/lib/libc/machine/` | `memchr.s`, `memcpy.s`, `memmove.s`, `memset.s`, `strcmp.s`, `strcpy.s`, `strlen.s`, `strncpy.s` | `newlib` R5900 16-byte quadword string and memory routines. |
| `src/lib/libkernl/` | `klib.s`, `sif_cache.s` | EE kernel syscall stubs and `sceSifWriteBackDCache`. |
| `src/lib/libmpeg/` | `mm.s` | MMI/VU0 MPEG-2 motion-compensation predictors (8 luma, 8 chroma) and macroblock copy/add writers (`_copyRefImage`, `_copyAddRefImage`). |

## Data-only assembly files (`src/data/`, 2 files)

Two `.s` files emit data sections rather than EE instructions:

- `src/data/vu0_microcode.s` (`.rdata`, `0x002b1900`–`0x002b1ae8`, 488 bytes): 61 8-byte VU0 microcode instructions
  uploaded to VU0 micro-memory at startup by `pglInit()` (`pglUploadVuProgram()`).
- `src/data/sbss_globals.s` (`.sbss`, `0x002b2f80`–`0x002b3084`, 260 bytes): small uninitialized globals and base-class
  RTTI storage in exact link order.

## Hardware instructions without C operators

Hardware-only R5900, COP0, FPU, MMI, and VU0 inline-assembly wrappers live in `include/ee_fpu.h`, `include/ee_vu0.h`,
`include/ee_mmi.h`, `include/ee_cpu.h`, and `include/pgl_context.h`:

| Instructions | Defining headers and primary callers |
| --- | --- |
| `max.s`, `min.s`, `sqrt.s`, `rsqrt.s` | `include/ee_fpu.h` (including `fourthRoot()` used in `src/boot/menu_drawables.cpp`). |
| VU0 macro-mode (`lqc2`, `qmtc2`, `vmadd`, `vclipw`, etc.) and 128-bit MMI (`pextlw`, `pcpyld`, `ppacb`, etc.) | `include/ee_vu0.h`, `include/ee_mmi.h`, and `include/pgl_context.h`; called by `src/boot/pgl_*.c`, `src/boot/pglu_*.c`, `src/boot/mesh_submit.cpp`, and `src/boot/videodec.c`. |
| `mfc1`, `mtc1` | `include/ee_fpu.h` and `include/ee_mmi.h` for bitwise float/integer transfers (e.g., `src/boot/race_step.cpp`). |
| `di`, `ei`, `mfc0` | Sony SDK `DI`/`EI` macros and `include/ee_cpu.h` (`src/boot/allocator.cpp`, `src/boot/pgl_path.c`). |
| `sync`, `sync.l`, `cache` | `include/ee_cpu.h` before DMA chains (`src/boot/pgl_dma.c`, `src/boot/pgl_end_frame.c`, `src/boot/mpeg_motion.c`) and in `src/boot/kernel_io.c`. |
| `pref` | `include/ee_cpu.h` in triangle and wall scan loops (`src/boot/course_surface.cpp`). |
| `mfpc`, `mtpc`, `mtps` | `include/ee_cpu.h` for EE performance counters in `src/boot/pglu_textures.c`. |

## Inline assembly where C has a syntax

Fifteen routines use inline assembly where standard C has an expression syntax.

### Float to integer: `cvt.w.s` (14 routines, 41 instructions)

Fourteen routines convert single-precision floats directly with `cvt.w.s` and `mfc1`: `pglAlphaFunc()`,
`pglBlendFunc()`, `pglOffsetY()`, `pglDepthBuffer()`, `pglClear()`, `pglScaleAccum()`, `pglAccumulate()`,
`pglFogColor3f()`, `pglColor3f()`, `pglColor4f()`, `pglPackColor()`, `pglLightVertices()`, `pglTexRectf()`, and
`RacePS2Festival::draw()`. Every `cvt.w.s` instruction in `PAPX_902.03` (41 in total) resides in these 14 routines.
`ee-gcc 2.9-ee-990721` disables its R5900 `fix_truncsfsi2` pattern and emits calls to `fptosi` for plain `(int)x`
casts, so no plain C cast can emit `cvt.w.s`.

### Float to double: `%F` in `formatToTarget()`

The `%F` branch of `formatToTarget()` (`src/boot/print_format.cpp`) widens a 32-bit float bit pattern to IEEE-754
double bits using one 12-instruction inline assembly block at `[0x00247278, 0x002472a8)`. That it was hand-written
inline assembly in the original source is **inferred, not proven**:

- **Schedule order:** prior exhaustive trials compiled all 69,816 dependency-respecting instruction orderings of the
  block (including surrounding load/copy instructions), producing 14 distinct compiler schedules, all placing
  `lui 0x7fe0` before `dsll` by 29. `PAPX_902.03` has `dsll` first; a single inline-assembly statement prevents
  post-allocation reordering.
- **Constant synthesis:** both exponent biases (`0x380`, `0xc80`) build with `li` followed by `dsll32` by 20 rather than
  the compiler's folded `ori` + `dsll32` by 14 or 16 (used by 197 of 202 shift-built 64-bit constants in `.text`).
- **Register assignment:** with five early-clobber scratch operands and no fixed register names, the block receives the
  exact registers of `PAPX_902.03` while the surrounding 880 instructions compile identically.

What remains open: an eliminated branch could also have constrained scheduling (a loop boundary would have 8-byte
aligned `0x002472ac`, which is not aligned), and the exact statement boundaries and operand ordering are inferred. No
tested plain C++ form reproduced the block; the closest plain C++ trial left five of the routine's 892 instructions
different.
