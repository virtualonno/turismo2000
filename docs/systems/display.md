# Display and DMA

The Emotion Engine separates DMA display-list storage (EE main RAM) from frame buffers and textures (4 MiB Graphics
Synthesizer local memory). One frame's EE display list can carry **two independent DMA chain heads** (`PGL_VIF_PATH`
for channel 1 / VIF1 at `0x10009000` and `PGL_GIF_PATH` for channel 2 / GIF at `0x1000a000`) inside a single 2 MiB
packet buffer, orthogonal to EE/GS double buffering. For packet contents and VU1 execution, see
[the renderer](renderer.md).

## Interlaced NTSC mode and double buffering

`AppDisplay::initialize()` (`src/graphics/display.cpp`) configures `PGL_INTERLACED`, `PGL_NTSC`, `PGL_FRAME_MODE`, and a
logical screen size of 640×448, then allocates two 640×224 `PGL_PSMCT32` `BackgroundSurface` buffers (`0x28000` GS
words each, `fieldMode = 1`, `scanMask = 0`). In frame mode, each NTSC field displays all 224 lines of one surface;
`pglField(PGL_FIELD_CURRENT)` shifts vertical coordinates by half a pixel on alternating fields.

`DmaPacketBuffers` (`src/app/dma_buffers.cpp`, 16-byte descriptor `g_dmaPacketBuffers` at `0x002667a8`) manages two
2 MiB `.bss` buffers: buffer A (`g_bootDmaPacketBufferA`) at `0x002b5280` and buffer B (`g_bootDmaPacketBufferB`) at
`0x004b5280`, followed by the `0x18000`-byte frame-thread stack (`g_frameThreadStack`) at `0x006b5280`.

```mermaid
sequenceDiagram
  participant Main as Main Thread (prio 12)
  participant Frame as runFrameThread (prio 6 -> 0 -> 6)
  participant Client as Active GameObject
  participant HW as VBlank + VIF1/GIF DMA

  Main->>Frame: startFrameThread() [stack 0x006b5280, 0x18000 B]
  loop while g_framePauseThreadId == -1
    Frame->>Frame: updateSequencer(), updateVoicesIfEnabled(), latch g_frameObject
    Frame->>Frame: g_controllerManager.update(), flip packets->current, pglDMABuffer(buf, 0x200000)
    opt g_frameObject != 0
      Frame->>Client: g_frameObject->update()
    end
    opt g_frameObject != 0
      Frame->>Client: pglNewFrame(), draw(frames->buffer[current]), bindDrawFrame(), pglEndFrame()
    end
    Frame->>HW: ChangeThreadPriority(0) -> pglSyncFrames(1) -> [if client] pglFinish()
    Frame->>HW: flip frames->current -> frames->buffer[current].show()
    alt g_frameStopThreadId != -1
      Frame->>Main: WakeupThread(stopper) -> ExitDeleteThread()
    else continue
      opt g_frameObject != 0
        Frame->>HW: pglExecute(0) [VIF1 0x10009000 + GIF 0x1000a000]
      end
      Frame->>Frame: ChangeThreadPriority(6)
    end
  end
  Note over Frame,Main: Outside inner loop: WakeupThread(g_framePauseThreadId), SleepThread() until resumeFrameThread()
```

`packets->current` flips **before** `update()` and `draw()`, whereas `frames->current` flips **after** `pglSyncFrames(1)`
and `pglFinish()`. Starting from both indices at `0`, the first draw writes into packet buffer B (`0x004b5280`) for
GS surface 0 (`0x00000`), and the second writes into packet buffer A (`0x002b5280`) for GS surface 1 (`0x28000`). A
display list is therefore built during field $n$, executed by VIF1/GIF during field $n + 1$, and scanned out during
field $n + 2$. Raising priority to `0` across VBlank wait, buffer swap, and `pglExecute(0)` prevents lower-priority
threads from delaying DMA kickoff. If `g_frameObject` is cleared to `0` before or during `update()`, drawing,
`pglFinish()`, and `pglExecute(0)` are skipped while `frames->current` still flips.

## GS local memory map (4 MiB = 1,048,576 words)

GS hardware registers address memory in 64-word blocks and 2,048-word hardware pages. `AppDisplay::allocateTextureMemory()`
instead partitions the 1,048,576 32-bit GS words into **32 allocator runs** (`PageCount = 32`) of `PageWords = 0x8000`
(32,768) words each, tagging every occupied slot in `pages[0..31]` with the first run index of its allocation (and
`FreePage = 0xff` when free). `AppDisplay::freeTextureMemory()` clears every contiguous slot matching `first = address >> 15`.

| GS word address | Run indices | Size (words) | Owner |
| --- | --- | ---: | --- |
| `0x00000`, `0x28000` | `0–4`, `5–9` | `0x28000` × 2 | Display surfaces 0 and 1 (`AppDisplay::initialize()`) |
| `0x50000` upward | `10–26` (dynamic) | first-fit runs | Course/menu textures, 32-bit colour targets, Z24 depth buffers, 256×256 reflections |
| `0xd0000` | unreserved | transient | Menu shrink work target (`src/menu/menu_drawables.cpp`) |
| `0xd8000`, `0xe8000` | `27–28`, `29–30` | `0x10000` × 2 | `TransientTextureBuffers` ping-pong upload slots (`src/graphics/buffer_pool.cpp`) |
| `0xf0000` | unreserved (inside `0xe8000`) | transient | Lens-flare work target (`pgluInitFlare()` passes `0xff0000`, truncated by GS bitfield width) |
| `0xf8000` | `31` | `0x8000` | `g_gameFont` texture bank (`loadGameFont()`) |

### Worked GS allocation and packet header trace

1. **GS allocator boundary:** each 640×224 `PSMCT32` display surface requests `0x28000` words at `start = 0`:
   `count = (0x28000 + 0x7fff) / 0x8000 = 5` runs. Two calls fill `pages[0..4] = 0` and `pages[5..9] = 5`, returning
   word addresses `0x00000` and `0x28000` and leaving 22 free runs (`10..31`). Any request whose `count` exceeds the
   largest contiguous run of `0xff` entries from `start >> 15` returns `-1`.
2. **`pglNewFrame()` dual-path layout:** `pglNewFrame()` (`src/graphics/pgl/pgl_frame.c`) rejects a null buffer, a nested open
   frame, or both paths disabled (returning `0`). On a fresh buffer starting at EE address `B`:
   - **Both paths enabled:** `B + 0x00` holds `PglFrameHeader` (`path[0] = B + 0x20`, `path[1] = B + 0x10`, two zero
     patch-list pointers); `B + 0x10` is reserved for `tail[1]` (GIF chain link); `B + 0x20` holds VIF1 `CNT(1)` + `BASE`
     + `OFFSET(428)`; `B + 0x30` holds `STCYCL(0x404)`, `STMOD`, `STMASK`, and `0xc0c0c0c0`; `ctx->packet` starts at
     `B + 0x40`.
   - **GIF path disabled (`pathDisabled[1] == 1`):** `path[1] = 0`, VIF1 setup shifts back one quadword to `B + 0x10`,
     and `ctx->packet` starts at `B + 0x30`.
   - **VIF path disabled (`pathDisabled[0] == 1`):** `path[0] = 0`, no VIF1 setup is emitted, `path[1] = B + 0x10`, and
     `ctx->packet` starts at `B + 0x10`.
3. **Kickoff:** `pglExecute(0)` (`src/graphics/pgl/pgl_dma.c`) resolves `0` to `ctx->frameHeader`, waits for VIF1 and GIF via
   `__pglDMASync()`, clears `gifCount` and `vifCount`, masks physical bits (`EE_PHYSICAL`), and starts each non-null
   chain head on channels 1 and 2.

Proof: `src/app/game_object.cpp`, `runFrameThread()`, `startFrameThread()`, `pauseFrameThread()`, `stopFrameThread()`; `src/graphics/display.cpp`, `AppDisplay::initialize()`, `AppDisplay::allocateTextureMemory()`, `AppDisplay::freeTextureMemory()`; `src/app/dma_buffers.cpp`, `DmaPacketBuffers::DmaPacketBuffers()`; `src/graphics/background_surface.cpp`; `src/graphics/buffer_pool.cpp`, `TransientTextureBuffers::allocate()`; `src/graphics/pgl/pgl_frame.c`, `pglDMABuffer()`, `pglNewFrame()`; `src/graphics/pgl/pgl_end_frame.c`, `pglEndFrame()`; `src/graphics/pgl/pgl_path.c`, `pglSyncFrames()`, `pglFinish()`; `src/graphics/pgl/pgl_dma.c`, `pglExecute()`; `include/app/app_display.h`, `include/graphics/background_surface.h`, `include/graphics/pgl.h`, `include/graphics/pgl_display_state.h`.
