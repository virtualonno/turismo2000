# Text and formatting

`PAPX_902.03` keeps four separate text/formatting engines: Polyphony's string formatter (`pdistd::formatToTarget()` in
`src/system/print_format.cpp`, reached via `sprintf()` and `vsprintf()`), PGL's GS bitmap text renderer (`pgluPrintf()`
and `__format_output()` across `src/graphics/pgl/pglu_textures.c` and `src/graphics/pgl/pgl_lighting.c`), `libkernl`'s diagnostic
`_printf()` (`src/sdk/libkernl/sif_command.c`), and `newlib`'s `vfprintf()` (`src/lib/libc/stdio/vfprintf.c`). On-screen race
and pause text uses `GameFont` (`src/graphics/font.cpp`) combined with both `sprintf()` and `pgluPrintf()`.

## Font loading and GS layout

`loadGameFont()` (`src/graphics/font.cpp`, `include/graphics/game_font.h`) loads `font.dat` from `GT2K.VOL` via `loadVolumeFile()`,
calls `rebaseFontFile()` to relocate the embedded `TexFile` and all five `PgluFont` glyph tables (`FONT_SIZE_COUNT = 5`),
reserves GS memory starting at word address `0xf8000` (`file->texture->blockCount << 6` words), remaps and uploads the
texture via `pgluUploadTextures()`, and selects size `1` (`GameFont::select()` -> `pgluSelectFont()`).

```mermaid
flowchart TD
  F["loadGameFont() -> loadVolumeFile('font.dat') -> rebaseFontFile() [5 PgluFont tables]"] --> G["allocateTextureMemory(blocks<<6, 0xf8000) -> pgluUploadTextures() -> GameFont::select(1)"]
  S["drawSpeed() / drawGear() / drawTimeLimit()"] --> SP["sprintf() -> vsprintf() -> pdistd::formatToTarget() -> PrintTarget::put() [8-byte arg stride, no NUL]"]
  SP --> P["pgluTextPosition(x, y) -> pgluPrintf() -> __format_output(pgluPutChar) -> GS sprite packets"]
  M["MPEG _Error1()"] --> SP
```

## `pdistd::formatToTarget()` and `PrintTarget`

- **8-byte argument stride:** `formatToTarget()` reads varargs via `nextFormatArg<T>(args)` (advancing `args += 8` and
  reading `*(T *)(args - 8)`), matching MIPS EABI64 64-bit register save slots even for 32-bit `int`, `short`, and `%F`
  float-bit inputs.
- **No NUL terminator:** `formatToTarget()` breaks when `*format == 0` without passing `0` to `PrintTarget::put()`.
  Formatting `"AB"` into a 3-byte buffer containing `"xyz"` returns `2` and leaves `"ABz"` ([findings.md](../findings.md)).
  `drawSpeed()` explicitly zeroes all 64 stack bytes before calling `sprintf()`, `drawTimeLimit()` zeroes its first
  five bytes, and `drawGear()` writes `text[1] = 0`; `_Error1()` in `src/sdk/libmpeg/mpeg_sequence.c` does not pre-clear its
  256-byte buffer.
- **`%F` float-to-double widening:** consumes an `int` slot, shifts left by 29, selects positive (`0x380`) or negative
  (`0xc80`) exponent bias shifted left by 52, and gates zero via mask `0x7fe00000` (bits 21–30), admitting upper
  subnormals such as `0x00200000` as double bits `0x3804000000000000` ($1.25 \times 2^{-127}$) ([findings.md](../findings.md),
  [assembly.md](../assembly.md)).
- **Additional parser quirks in `formatToTarget()`:** a negative `*` width sets `PLUS` instead of `LEFT`; octal and hex
  conversion computes `length = end - p` with `p` pointing one byte before the first digit; scientific notation
  (`%e`/`%E`) adds `4` to `count` for the exponent without emitting `sign` to `target->put()`.

## `pgluPrintf()` and GS glyph sprites

`pgluBeginText()` flushes pending GS registers, records a `DIRECT` GIF packet header, emits `TEST` (reading
`ctx->scanmsk & ~1`), `ALPHA` (`PGL_BLEND_ALPHA`), `TEX1`, `TEX0`, `CLAMP = 0`, `RGBAQ`, and `PRIM` (textured blended
sprite), and marks the text register bits dirty so later draws restore them. Each glyph in `pgluPutChar()` applies
packed bit-width kerning from `font->kerning[]` using `state->previousChar`, emits two `UV`/`XYZ` vertex pairs into the
active packet, and advances `pen.xy.x` by `(letterSpacing + g->advance) << 4`. `pgluEndText()` patches the `DIRECT`
quadword count and GIF tag NLOOP count.

### Worked coordinate and line-advance trace

`pgluTextPosition()` and `pgluPutChar()` (`src/graphics/pgl/pglu_textures.c`) convert screen coordinates to 12.4 GS fixed-point
subpixels using `shift = ctx->fieldEnabled ? 3 : 4` (halving vertical scale in interlaced field mode because a field
surface is 640×224 rather than 640×448):

1. **Positioning:** with `frame.start.xy = (0, 0)` and `viewport = (0, 0)`, calling `pgluTextPosition(2, 3)` stores
   `lineStart.xy.x = 2 << 4 = 32`. When `fieldEnabled` is nonzero, `lineStart.xy.y = 3 << 3 = 24`; when `fieldEnabled`
   is zero, `lineStart.xy.y = 3 << 4 = 48`.
2. **Newline and carriage return:** with `font->height = 12` and `state->lineSpacing = 2` (`height + lineSpacing = 14`),
   `pgluPutChar('\n')` resets `pen.xy.x` to `lineStart.xy.x`, clears `previousChar = -1`, and adds `14 << 3 = 112` to
   `pen.xy.y` when `fieldEnabled != 0` or `14 << 4 = 224` when `fieldEnabled == 0`. `pgluPutChar('\r')` resets
   `pen.xy.x` and `previousChar` without changing `pen.xy.y`.
3. **Missing font guard:** if `gPgluState.font == 0`, `pgluPutChar()` immediately returns `-1`, causing
   `__format_output()` to abort and `pgluPrintf()` to log `"__format_output error.\n"`.

Proof: `src/graphics/font.cpp`, `rebaseFontFile()`, `loadGameFont()`, `freeGameFont()`; `src/system/sprintf.cpp`, `sprintf()`; `src/system/vsprintf.cpp`, `vsprintf()`, `PrintTarget::put()`; `src/system/print_format.cpp`, `formatToTarget()`; `src/graphics/pgl/pglu_textures.c`, `pgluSelectFont()`, `pgluTextPosition()`, `pgluPrintf()`, `pgluBeginText()`, `pgluEndText()`, `pgluPutChar()`; `src/graphics/pgl/pgl_lighting.c`, `__format_output()`; `src/hud/race_hud.cpp`, `drawSpeed()`; `include/graphics/game_font.h`, `include/system/print_format.h`, `include/graphics/pgl_format.h`, `include/graphics/pglu.h`.
