# The renderer

`PAPX_902.03` renders through Polyphony's OpenGL-style packet library, PGL (`pglInit()` prints verbatim
`PDI-GL Ver.1.01d,00111,16,2,2,Feb 14 2000,08:40:04,`), layered with PGLU helpers (`src/graphics/pgl/pgl_*.c`,
`src/graphics/pgl/pglu_textures.c`, `src/graphics/pgl/pglu_sprites.c`, `src/graphics/pgl/pglu_vu0.S`, `include/graphics/pgl.h`, `include/graphics/pglu.h`,
`include/graphics/pgl_context.h`, `include/graphics/pgl_display_state.h`). Calls do not draw immediately; they append DMA tags and GS
register packets to the active 2 MiB EE display-list buffer, executed asynchronously on VIF1 (`0x10009000`, DMA
channel 1) and GIF (`0x1000a000`, DMA channel 2).

## Hardware layout: VU0, VU1, and EE packet buffers

- **VU0 persistent state:** `pglu_vu0.S` keeps the active 4×4 matrix in `vf28`–`vf31` across calls and stores viewport
  scale (`PGL_VU0_SCALE`), offset (`PGL_VU0_OFFSET`), limits (`PGL_VU0_LIMITS`), clip scale (`PGL_VU0_CLIP_SCALE`),
  saved modelview/projection/texture matrices (quadwords 4–15), and matrix stacks (`PGL_VU0_MODELVIEW_STACK` depth 16,
  `PGL_VU0_PROJECTION_STACK` depth 2, `PGL_VU0_TEXTURE_STACK`) in VU0 data memory. `pgluUpdateMatrix()` multiplies
  projection × modelview into `vf24`–`vf27`.
- **VU1 double-buffered data memory (2 × 428 quadwords):** `pglNewFrame()` sets `BASE = 0` and `OFFSET = 428`. Each
  428-quadword half maps `0–63` vertices (`PGL_VU_VERTICES`), `64–127` texture coordinates (`PGL_VU_TEXCOORDS`),
  `128–191` colours/normals (`PGL_VU_COLORS`), `192` GIF strip tag (`PGL_VU_STRIP_TAG`), `193–200` transform + viewport
  vectors (`PGL_VU_TRANSFORM`), `201–209` lights or reflection matrix (`PGL_VU_LIGHTING`), `210–224` register writes
  (`PGL_VU_REGISTERS`), and `225+` GS output buffer.
- **Bidirectional EE packet buffer:** inside each 2 MiB buffer (`pglDMABuffer()`), DMA packets grow upward from
  `ctx->packet` while transient scratch allocations (`pglAllocatePacket()`, CPU-lit strip colours/UVs, and unconsumed
  FRAME/XYOFFSET notes) grow downward from `ctx->packetEnd`. Four routines check for collision and print
  `"DMA buffer exhausted"`.

## Boot microcode decode and upload

`pglInit()` resets the GS (`pglResetGraph()`), initializes VIF0 (`0x10008000`), VIF1 (`0x10009000`), and GIF
(`0x1000a000`) via `pglInitDma()`, decodes the encrypted VU1 table `gVu1Microcode` (`src/graphics/pgl/pglu_textures.c`,
assembled from `src/graphics/pgl/vu1_microcode.vsm` into generated `vu1_microcode_data.inc`, 9,176 bytes) in place with
`pglDecodeMicrocode()`, installs `pglVBlankHandler()` on both VBlank and VIF1 interrupts, and
uploads both microcode programs via `pglUploadVuProgram()`:

```mermaid
flowchart LR
  I["pglInit() [print Ver.1.01d, Feb 14 2000,08:40:04]"] --> D["pglInitDma() [VIF0 0x10008000, VIF1 0x10009000, GIF 0x1000a000]"]
  D --> DEC["pglDecodeMicrocode(gVu1Microcode, 9176 B)"]
  DEC --> U0["pglUploadVuProgram(VU0, 0, 488 B) -> eeSyncMemory() -> FlushCache(0) -> pglSendDmaChain(0) -> __pglDMASync(0)"]
  U0 --> U1["pglUploadVuProgram(VU1, 0, 9176 B) -> eeSyncMemory() -> FlushCache(0) -> pglSendDmaChain(1) -> __pglDMASync(1)"]
```

### Worked microcode upload boundary trace

`pglUploadVuProgram()` (`src/graphics/pgl/pgl_dma.c`) computes `count = ((size + 15) >> 4) * 2` 8-byte instruction slots,
splitting into chunks of at most 256 slots (`PGL_VIF_MPG` encodes 256 as `(256 & 255) = 0`) with `PGL_DMA_REF | (n >> 1)`:

- **VU1 (`size = 9176` bytes = 1,147 instructions):** `((9176 + 15) >> 4) * 2 = 574 * 2 = 1148` transfer slots (rounding
  up by one slot to align to 16-byte DMA quadwords, not an extra authored instruction). The chain emits four 256-slot
  `MPG` tags (`QWC = 128` each, count field `0`, addresses `0, 256, 512, 768`), one 124-slot `MPG` tag (`QWC = 62`,
  address `1024`), and one `PGL_DMA_END` tag.
- **VU0 (`size = 488` bytes = 61 instruction pairs in `src/graphics/pgl/vu0_microcode.vsm`):** `((488 + 15) >> 4) * 2 = 62` transfer
  slots (`QWC = 31`), emitted as one `MPG` tag at address `0` plus `PGL_DMA_END`.

## Dual paths and interrupt rendezvous

`pglPath()` switches mid-frame between `PGL_VIF_PATH` (0, VIF1/VU1, GS context 1) and `PGL_GIF_PATH` (1, GIF, GS
context 2) inside one packet buffer, linking prior segments with `NEXT` tags. To prevent VIF1 from drawing with an
in-flight GIF texture upload, `TransientTextureBuffers::upload()` (`src/graphics/buffer_pool.cpp`) emits
`pglAppendInterruptTag(PGL_PATH_SIGNAL | PGL_PATH_WAIT)` on both paths:

```mermaid
sequenceDiagram
  participant G as GIF Path (ch 2, ctx 2)
  participant V as VIF1 Path (ch 1, ctx 1)
  participant ISR as pglVBlankHandler / pglDmaHandler

  G->>G: pgluAppendTextureUpload(file->images)
  V->>V: finish prior strips
  G->>ISR: CNT + PGL_INTERRUPT | SIGNAL | WAIT -> pglDmaHandler()
  V->>ISR: VIF1 FLUSHA + PGL_INTERRUPT | SIGNAL | WAIT -> pglVBlankHandler()
  Note over ISR: gifCount / vifCount signed counters let either path arrive first; arriving second resumes the paused channel (D2_CHCR STR or EE_VIF1_RESUME)
  V->>V: pglRequestTextureFlush() -> draw with uploaded texture
```

Because `gPglDisplay.gifCount` and `gPglDisplay.vifCount` start at `0` in `pglExecute()`, whichever path hits `WAIT`
first decrements its counter to `-1` and pauses; when the partner hits `SIGNAL`, it increments that counter back to `0`
and restarts the paused channel.

## Registers, strips, and VU1 entry points

State mutators update shadow GS registers in `gPglContext` and set bits in `ctx->dirty` (bits `0–12` context 1, `16–28`
context 2, `32–41` shared). `pgluFlushRegisters()` emits dirty registers directly ahead of rectangles/clears/text;
`__pglUnpackFlush()` unpacks them into `PGL_VU_REGISTERS` so VU1 flushes them in sync with double-buffered strips.

- **Array strips (`pglTriangleStrip()`):** accept 3–64 vertices (used by menus, HUD, smoke); when lighting is enabled,
  the EE computes lit colours via `pglLightVertices()`.
- **Pre-packed mesh strips (`pgluCallTstrip()` -> `pgluDrawTstripList()`):** emit one `PGL_DMA_REF` tag per strip that
  simultaneously unpacks strip $i$ while `MSCAL` runs strip $i - 1$, then flushes the final strip with `PGL_DMA_CNT`.
  Because VU1 double-buffers data, reflections and updated lights upload across two consecutive strips.
- **VU1 program selection (`pglSelectVuProgram()`):** picks base address `PGL_VU_DRAW` (163, unclipped),
  `PGL_VU_DRAW_CLIPPED` (173), `PGL_VU_DRAW_FRONT` (183), or `PGL_VU_DRAW_BACK` (193). `pgluDrawTstripList()` subtracts
  `1` (`PGL_VU_WITH_TRANSFORM`) when uploading a fresh transform, subtracts `5` (`PGL_VU_WITH_REGISTERS`) when flushing
  dirty GS registers, and adds `40` (`PGL_VU_WITH_SHADING`) with `ITOP` selecting `PGL_VU_SHADE_LIGHTS`,
  `PGL_VU_SHADE_REFLECTION`, or `PGL_VU_SHADE_HIGHLIGHT`.

## Bounded non-active paths

In the current source, no call site sets `gPgluState.primOverride` (so `pgluCallMaskedStrip()` is only reached if that
flag is nonzero), no call site passes `PGL_UNUSED_16` to any read test (only stored via `pglEnable()`/`pglDisable()`),
and `pglShadingMode()` stores arbitrary bytes (`__pglShading()` handles `0` and `4` like the named modes and prints
`"Sorry, Not yet implemented."` for `1`). For scene and car mesh submission layered above PGL, see
[meshes and reflections](meshes-and-reflections.md).

Proof: `src/graphics/pgl/pgl_dma.c`, `pglInitDma()`, `pglExecute()`, `pglUploadVuProgram()`, `pglSelectVuProgram()`, `__pglDMASync()`; `src/graphics/pgl/pgl_path.c`, `pglPath()`, `pglAppendInterruptTag()`; `src/graphics/pgl/pglu_textures.c`, `pglInit()`, `pglVBlankHandler()`, `pglDmaHandler()`, `pgluDrawTstripList()`, `pgluUpdateMatrix()`; `src/graphics/pgl/pgl_color.c`, `src/graphics/pgl/pgl_transform.c`, `src/graphics/pgl/pgl_primitives.c`, `src/graphics/pgl/pgl_lighting.c`; `src/graphics/pgl/pglu_vu0.S`; `src/graphics/buffer_pool.cpp`, `TransientTextureBuffers::upload()`; `include/graphics/pgl.h`, `include/graphics/pgl_context.h`, `include/graphics/pgl_display_state.h`, `src/graphics/pgl/vu0_microcode.vsm`, `src/graphics/pgl/vu1_microcode.vsm`.
