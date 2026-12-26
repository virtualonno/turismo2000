# Constructs the original's bytes need

The original's code has constructs that plain C would not write: a local it declares and never uses, two arms of a test that are the same, a jump where no loop compiles alike. Each one below is in the source because the original's bytes need it; the first list says what each is and why, the second keeps the few whose cause is not established.

60 constructs in 24 routines: 19 whose cause is established and 41 whose cause is not; 96 more in 10 routines written so in a published source.

## What the original has, and why

A jump the original takes where every loop and conditional tried compiles differently. (17)

- `src/ai/ai_line_control.cpp`, `updateAiDrivingControls`: `goto stay;`; `goto tryRight;`
  Goto tryRight and goto stay jump into the arms of the choice of a line to pass on.
- `src/race/course_surface.cpp`, `getCameraPathEnd`: `goto end;`
  Replacing goto end with switch break, direct case return, or if-else alters branch layout and adds 4 to 8 bytes.
- `src/race/course_surface.cpp`, `getCameraShotEnd`: `goto variable;`
  Replacing goto variable with switch break, direct case return, or if-else alters branch layout and changes routine size by -28 to +4 bytes.
- `src/movie/movie_demux.c`, `pcmCallback`: `goto retry;`
  Replacing backward goto retry with a structured for or do-while loop triggers ee-gcc loop optimization and alignment notes absent from the original binary.
- `src/movie/movie_demux.c`, `videoCallback`: `goto retry;`
  Replacing backward goto retry with a structured for or do-while loop triggers ee-gcc loop optimization and alignment notes absent from the original binary.
- `src/graphics/pgl/pglu_textures.c`, `pglDmaHandler`: `goto stopped;`
  Goto stopped sends case 6 to the stop block of the default arm.
- `src/system/print_format.cpp`, `formatToTarget`: `goto convert;`; `goto defaultPrecision;`; `goto floating;`; `goto integer;` (2 places); `goto output;`
  Goto output, goto integer, goto convert, goto defaultPrecision and goto floating join arms of one switch to blocks they share, and every structured form tried changes the routine's size.
- `src/sound/sequencer.c`, `stepSequenceTracks`: `goto trackDone;`
  Replacing goto trackDone with switch break and an if guard or while loop exit adds loop-body checks and alters register allocation.
- `src/sdk/libkernl/sif_command.c`, `_printf`: `goto modifier;` (3 places)
  Replacing goto modifier with a structured for loop around the switch inserts loop notes that reorder registers and basic blocks.

A declaration nothing uses whose presence still changes how the compiler lays out the routine. (1)

- `src/sdk/libkernl/file_rpc.c`, `sceIoctl`: `struct IoctlRequest { int fd, command; unsigned int arg; } packet;`
  The SDK ioctl stub keeps a 64-byte frame with an unused request slot at the bottom.

An operation and its inverse that compute nothing, which the original's code still reflects. (1)

- `src/physics/feedback_curve.cpp`, `loadEnvironmentSettings`: `(volatile int &)g_wallImpactSpeedRetentionAlternate`
  Without the volatile reference EE GCC schedules the last store into the return delay slot.

## Kept with the cause not established

Inline assembly substituting for ordinary C operations rather than hardware-only instructions. (41)

- `src/graphics/pgl/pgl_accum.c`, `pglAccumulate`: `__asm__ volatile ("cvt.w.s %0, %0" : "+f"(scaled));`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_accum.c`, `pglClear`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_accum.c`, `pglFogColor3f`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"` (3 places)
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_accum.c`, `pglScaleAccum`: `__asm__ volatile ("cvt.w.s %0, %0" : "+f"(scaled));`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_alpha.c`, `pglAlphaFunc`: `__asm__ volatile ("cvt.w.s %0, %0" : "+f"(scaled));`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_alpha.c`, `pglBlendFunc`: `__asm__ volatile ("cvt.w.s %0, %0" : "+f"(scaled));`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_color.c`, `pglColor3f`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v));` (8 places)
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_color.c`, `pglColor4f`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v));` (8 places)
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_color_pack.c`, `pglPackColor`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"` (4 places)
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_depth_buffer.c`, `pglDepthBuffer`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_lighting.c`, `pglLightVertices`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"` (6 places)
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_primitives.c`, `pglTexRectf`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"` (4 places)
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/graphics/pgl/pgl_viewport.c`, `pglOffsetY`: `__asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"`
  Plain C casts from float to int call the library helper fptosi on this compiler instead of using the FPU word-conversion instruction.
- `src/system/print_format.cpp`, `formatToTarget`: `__asm__ ("li %2, 0x380\n\t"`

## Written so in a published source

Each construct below is written this way in a published source the routine derives from: it is not kept only for the compiled bytes, and is counted apart from the constructs above. (96)

A jump the routine's published source writes: the routine derives from that source and keeps its form. (91)

- `src/lib/libc/stdio/findfp.c`, `__sfp`: `goto found;`
  Cygnus newlib 1.8.2 stdio slot allocator uses goto found verbatim.
- `src/lib/libc/stdio/fvwrite.c`, `__sfvwrite`: `goto err;` (6 places)
  Cygnus newlib 1.8.2 stdio vector writer declares register FILE and uio parameters and jumps to err verbatim.
- `src/lib/libc/stdio/vfprintf.c`, `_vfprintf_r`: `goto done;` (2 places); `goto error;` (36 places); `goto hex;`; `goto nosign;` (3 places); `goto number;`; `goto reswitch;` (2 places); `goto rflag;` (11 places); `goto skipsize;`
  Cygnus newlib 1.8.2 formatted printer uses its upstream state-machine gotos verbatim.
- `src/lib/libc/stdlib/dtoa.c`, `_dtoa_r`: `goto bump_up;` (2 places); `goto fast_failed;`; `goto no_digits;` (2 places); `goto one_digit;` (2 places); `goto ret1;` (3 places); `goto ret;` (6 places); `goto round_9_up;` (2 places); `goto roundoff;`
  David M. Gay 1991 dtoa in Cygnus newlib 1.8.2 uses these exit and rounding gotos verbatim.
- `src/lib/libc/stdlib/mprec.c`, `_b2d`: `goto ret_d;`
  David M. Gay 1991 multiprecision helper in Cygnus newlib 1.8.2 uses goto ret_d verbatim.
- `src/lib/libgcc/tinfo2.cc`, `__throw_type_match_rtti`: `goto fail;` (6 places)
  GNU GCC 2.9 C++ RTTI runtime uses goto fail across pointer-conversion checks verbatim.
- `src/lib/libm/kernels.c`, `__kernel_rem_pio2f`: `goto recompute;`
  SunPro FDLIBM 1993 range reduction __kernel_rem_pio2f in Cygnus newlib 1.8.2 uses goto recompute verbatim.

A construct the routine's published source writes: the routine derives from that source and keeps its form. (2)

- `src/lib/libgcc/dp-bit.c`, `__pack_d`: `if (src->class == CLASS_QNAN || 1)`
  GNU GCC 2.9 floating-point runtime library pack_d writes this quiet-NaN branch verbatim.
- `src/lib/libgcc/fp-bit.c`, `__pack_f`: `if (src->class == CLASS_QNAN || 1)`
  GNU GCC 2.9 single-precision floating-point runtime library pack_d writes this quiet-NaN branch verbatim.

A register declaration the routine's published source writes: the routine derives from that source and keeps its form. (3)

- `src/lib/libc/stdio/findfp.c`, `__sfmoreglue`: `register int n;`
  Cygnus newlib 1.8.2 stdio glue allocator declares register int n verbatim.
- `src/lib/libc/stdio/fvwrite.c`, `__sfvwrite`: `register FILE *fp;`; `register struct __suio *uio;`
  Cygnus newlib 1.8.2 stdio vector writer declares register FILE and uio parameters and jumps to err verbatim.
