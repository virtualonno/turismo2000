# Assembly

`PAPX_902.03` contains all 15 non-C/C++ linked source units in the repository: three game `.S` units, eleven
standard-library/runtime `.s` units, and one VU0 `.vsm` microcode unit (plus the VU1 `.vsm` microcode source assembled
into a generated include for `src/graphics/pgl/pglu_textures.c`). The other 244 of 259 EE source units (`94.2%`: 118
`.c`, 6 `.cc`, 120 `.cpp`) and all 238 IOP source units across the six `.IRX` modules (`0` IOP `.s` files, `0` IOP
inline `__asm__`) are compiled C or C++ (`482/497` = `97.0%` across the full disc). The game inventory below classifies
every retained non-library assembly unit by provenance; a matching byte stream alone does not prove that its original
source was assembly.

## Game assembly units (3 units)

| Unit | Category | Binary role and witness |
| --- | --- | --- |
| `src/app/crt0.S` | `abi_trampoline_or_crt` | `_start` clears the 16-byte `.sbss`/`.bss` span, performs `SetupThread` and `SetupHeap` syscalls before entering `main()`, then provides `_exit` and `_root`; range `0x00200000`–`0x002000c0`. |
| `src/sound/sound_voice.S` | `handwritten_asm_proven` | The 24-voice driver (`allocateSoundVoice()`, `detachVoiceHandle()`, `stopSoundVoice()`, `startSoundVoice()`, `setVoicePitch()`, `setVoicePriority()`, `setVoiceVolume()`) retains the PlayStation R3000A load-delay `nop` schedule of Polyphony Digital's PS1 *Gran Turismo 2* resident voice driver and computes the widened 44-byte `SoundVoice` stride as `(4i + i) * 8 + 4i` in `$at`; range `0x00231b3c`–`0x00231ef8` ([findings.md](findings.md)). |
| `src/graphics/pgl/pglu_vu0.S` | `handwritten_asm_proven` | `pgluMultMatrix()` (`0x002457dc`) branches into the middle of `pgluMultiplyVuMatrix()` (`0x002457c4`), `pgluTransformVector()` (`0x00245a20`) branches backward into shared setup before its own entry point, `pgluScaleInverseY()` (`0x0024589c`) falls directly through into `pgluScale()` (`0x002458b0`), `pgluSinCosDegrees()` returns sine and cosine in VU0 registers, `pgluTransformReflectionTexCoords()` loops with trapping `addi`, and the active 4×4 matrix persists in VU0 `vf28`–`vf31`; range `0x0024555c`–`0x00245c18`. |

`src/app/crt0.S` is an ABI/CRT startup unit, not a game algorithm. The two `handwritten_asm_proven` game units carry
binary witnesses that ordinary `ee-gcc 2.9` C/C++ does not express as a single routine: cross-entry control flow,
persistent VU0 coprocessor register state, trapping `addi` loops, and retained R3000A load-delay scheduling. All three
game `.S` units use `#include <regdef.h>` with named GPRs (`0` numeric GPR operands). No game unit is classified as
`compiler_unresolved`.

## Standard-library/runtime assembly (11 units)

| Library area | Units | Provenance |
| --- | --- | --- |
| `src/lib/libc/machine/` | `memchr.s`, `memcpy.s`, `memmove.s`, `memset.s`, `strcmp.s`, `strcpy.s`, `strlen.s`, `strncpy.s` | `newlib` R5900 16-byte quadword string and memory routines. |
| `src/lib/libkernl/` | `klib.s`, `sif_cache.s` | EE kernel syscall stubs and `sceSifWriteBackDCache`. |
| `src/lib/libmpeg/` | `mm.s` | MMI/VU0 MPEG-2 motion-compensation predictors (8 luma, 8 chroma) and macroblock copy/add writers (`_copyRefImage`, `_copyAddRefImage`). |

## Vector Unit microcode assembly (`.vsm`)

- `src/graphics/pgl/vu0_microcode.vsm` (`.rdata`, `0x002b1900`–`0x002b1ae8`, 488 bytes, 61 instruction pairs) defines
  the VU0 microcode uploaded at startup by `pglInit()` (`vu0_mult_matrix`, `vu0_reflect_texcoord`, `vu0_atan`, and
  `vu0_atan_ratio`).
- `src/graphics/pgl/vu1_microcode.vsm` (`.data` via generated `vu1_microcode_data.inc` in
  `src/graphics/pgl/pglu_textures.c`, `0x0029c680`–`0x0029ea58`, 9,176 bytes, 1,147 instruction pairs) defines the VU1
  transform, directional lighting, reflection UV, specular highlight, strip draw, backface/frontface culling, and
  6-plane Sutherland–Hodgman clipping pipeline; the build applies the LCG byte XOR (`seed = 0x32277070`,
  `mul = 0x5d588b65`, `add = 1`) that `pglDecodeMicrocode()` inverts at boot.

Neither file is an EE code unit or a synthetic `src/data/` split.

## Hardware intrinsic boundary

VU0 macro-mode operations, hardware FPU instructions (`max.s`, `min.s`, `sqrt.s`, `rsqrt.s`, `cvt.w.s`, `mfc1`,
`mtc1`), CPU-control instructions, 128-bit MMI operations, and cache/synchronization instructions are confined to four
narrow headers: `include/system/ee_vu0.h`, `include/system/ee_fpu.h`, `include/system/ee_cpu.h`, and
`include/system/ee_mmi.h` (leaving zero raw inline `__asm__` in `include/graphics/pgl_context.h`). Across all 482
compiled EE and IOP C/C++ translation units (`src/**/*.c`, `src/**/*.cc`, `src/**/*.cpp`), zero files carry unwrapped hardware
inline assembly, file-scope `.eh_frame` aliases, or library/SDK symbol-alias `__asm__` directives; the sole remaining
`__asm__` statement in C/C++ source is the owner-reviewed `%F` float-to-double widening block in `formatToTarget()`
(`src/system/print_format.cpp`) documented below:

| Instructions | Defining headers and primary callers |
| --- | --- |
| `max.s`, `min.s`, `sqrt.s`, `rsqrt.s`, `cvt.w.s` | `include/system/ee_fpu.h` (including `fourthRoot()` in `src/menu/menu_drawables.cpp` and `eeFloatToInt()` / `eeConvertFloatToWord()` across the 14 PGL and festival routines that emit all 41 `cvt.w.s` conversions in `PAPX_902.03`; `ee-gcc 2.9-ee-990721` disables `fix_truncsfsi2` and lowers plain `(int)x` casts to `fptosi`). |
| VU0 macro-mode (`lqc2`, `qmtc2`, `vmadd`, `vclipw`, `vmove`, `vlqi`, etc.) and 128-bit MMI (`pextlw`, `pcpyld`, `ppacb`, etc.) | `include/system/ee_vu0.h` and `include/system/ee_mmi.h`; called by `include/graphics/pgl_context.h`, `src/graphics/pgl/pgl_*.c`, `src/graphics/pgl/pglu_*.c`, `src/graphics/mesh_submit.cpp`, and `src/movie/videodec.c`. |
| `mfc1`, `mtc1` | `include/system/ee_fpu.h` and `include/system/ee_mmi.h` for bitwise float/integer transfers (e.g., `src/race/race_step.cpp`). |
| `di`, `ei`, `mfc0` | Sony SDK `DI`/`EI` macros and `include/system/ee_cpu.h` (`src/system/allocator.cpp`, `src/graphics/pgl/pgl_path.c`). |
| `sync`, `sync.l`, `cache` | `include/system/ee_cpu.h` before DMA chains (`src/graphics/pgl/pgl_dma.c`, `src/graphics/pgl/pgl_end_frame.c`, `src/sdk/libmpeg/mpeg_motion.c`) and in `src/sdk/libkernl/kernel_io.c`. |
| `pref` | `include/system/ee_cpu.h` in triangle and wall scan loops (`src/race/course_surface.cpp`). |
| `mfpc`, `mtpc`, `mtps` | `include/system/ee_cpu.h` for EE performance counters in `src/graphics/pgl/pglu_textures.c`. |

## Inline assembly where C has a syntax

One routine retains evidenced inline assembly directly in C/C++ source where standard C has an expression syntax
(backed by an owner-reviewed binary witness):

### Float to double: `%F` in `formatToTarget()`

The `%F` branch of `formatToTarget()` (`src/system/print_format.cpp`) widens a 32-bit float bit pattern to IEEE-754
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
