# MPEG and IPU

MPEG-2 video decoding combines Sony's `libmpeg` (`src/sdk/libmpeg/mpeg_stream.c`, `mpeg_sequence.c`, `mpeg_picture.c`,
`mpeg_slice.c`, `mpeg_motion.c`, `mpeg_dma.c`, `src/lib/libmpeg/mm.s`), `libipu` (`src/sdk/libipu/libipu.c`), and the
application's `ViBuf` DMA ring controller in `src/movie/videodec.c` (`include/sdk/mpeg_decode.h`, `include/system/ee_hw_regs.h`,
`include/movie/movie_decoder.h`). Two EE DMA channels feed the Image Processing Unit (IPU):
channel 4 (`toIPU`, `D4_*`) streams 2,048-byte compressed video blocks into the IPU input FIFO, and channel 3
(`fromIPU`, `D3_*`) reads decoded DCT blocks and CSC RGB output back out.

## Memory architecture: input ring, scratchpad, and reference frames

- **Compressed video ring (`ViBuf`):** 256 blocks × 2,048 bytes (`524,288` bytes) paired with 257 uncached 16-byte DMA
  tags (`256` `VI_TAG_REF` tags plus a wraparound `VI_TAG_NEXT` tag at index `256` pointing back to tag `0`).
- **EE scratchpad layout (`0x70000000`, `_clearOnce()` in `src/sdk/libmpeg/mpeg_stream.c`):** two double-buffered
  `MpegScratchBuffer` structures (`MPEG_SCRATCH_BUFFERS` at `0x70000000`), each holding
  `4 × 4 × 384 + 384 × 2 = 6,912` bytes (`references` + `samples`), spanning `0x70000000`–`0x700035ff` (`0x3600` bytes).
  Immediately afterward, `gMpegPrediction` (`MPEG_SCRATCH_PREDICTION`) sits at `0x70003600` (384 halfwords). The
  64-element reference DMA tag array `gMpegReferenceDmaTagBuffer` (pointed to by `gMpegReferenceDmaTags`) sits in main RAM `.bss` at `0x006e7700`
  (`src/sdk/libmpeg/mpeg_sequence.c`).
- **Reference vs output macroblock size:** internal YCbCr 4:2:0 reference frames use `MPEG_MACROBLOCK_SIZE = 384` bytes
  per 16×16 macroblock (256 luma + 64 Cb + 64 Cr), whereas final IPU colour-space-converted RGBA32 output macroblocks
  in `VoBuf` occupy `16 × 16 × 4 = 1,024` bytes.

```mermaid
flowchart TD
  PROD["videoCallback() -> viBufBeginPut() [reserve dmaBlocks + 2]"] --> COPY["copy2area() to EE_UNCACHED(dest0/dest1) -> viBufEndPut()"]
  COPY --> ADD["mpegNodata() -> viBufAddDMA() [update D4 chain tags, start D4_CHCR]"]
  ADD --> IPU["IPU hardware (D4 toIPU / D3 fromIPU)"]
  SEQ["_clearOnce() -> scratchpad 0x70000000 (2 x 6912 B) + prediction 0x70003600"] --> INIT["_initSeq() -> _initRefImages() [3 buffers -> Frame, Top (+0), Bottom (+fieldMbs*384)]"]
  IPU --> SLICE["_pictureData0() -> _slice0() -> _decMB0() / _skipMB0() -> _motionComp0()"]
  INIT --> SLICE
  SLICE --> MC["_doMC(current ^ 1) [mm.s predictors + _copyRefImage() / _copyAddRefImage()]"]
  MC --> OUT["IPU CSC -> VoBuf 1024 B RGBA32 macroblocks"]
```

When `libmpeg` must load a default quantization matrix (`_setDefaultQM()`) or suspend bitstream DMA, it dispatches
`sceMpegCbStopDMA` / `sceMpegCbRestartDMA` -> `viBufStopDMA()` / `viBufRestartDMA()` (or `_defStopDMA()` /
`_defRestartDMA()` -> `sceIpuStopDMA()` / `sceIpuRestartDMA()` in `src/sdk/libipu/libipu.c`), saving `D4_*`, `D3_*`,
`IPU_BP`, and `IPU_CTRL` and rewinding `D4_MADR` by the buffered quadword count on restart.

## Worked reference-dimension and `ViBuf` ring traces

1. **Interlaced vs progressive macroblock rounding (`_initSeq()`, `_initRefImages()`, `src/sdk/libmpeg/mpeg_sequence.c`,
   `src/sdk/libmpeg/mpeg_dma.c`):**
   - For MPEG-2 interlaced 720×480 (`gMpegIsMpeg2 = 1`, `gMpegProgressiveSequence = 0`):
     `gMpegMbWidth = (720 + 15) / 16 = 45` columns;
     `gMpegMbHeight = 2 * ((480 + 31) / 32) = 2 * 15 = 30` rows (`gMpegFrameWidth = 720`, `gMpegFrameHeight = 480`).
     Each of the three reference buffers occupies `45 × 30 × 384 = 518,400` bytes. `forwardFrame` and `forwardTop`
     alias `EE_UNCACHED(buffer)`; `forwardBottom` adds `fieldMbs * 384 = (720 * 480 / 512) * 384 = 675 * 384 = 259,200`
     (`+0x3f480`) bytes before uncached conversion.
   - At height `481`: interlaced MPEG-2 rounds `2 * ((481 + 31) / 32) = 32` macroblock rows (`512` lines), whereas a
     progressive sequence rounds `(481 + 15) / 16 = 31` macroblock rows (`496` lines).
2. **`ViBuf` free-space guard (`viBufBeginPut()`, `src/movie/videodec.c`):**
   `inFlightBlocks = buf->dmaBlocks + 2` (reserving two safety blocks beyond active DMA blocks) and
   `freeBytes = (buf->blocks - inFlightBlocks) * 2048 - buf->readBytes`:
   - On an empty 256-block ring at `dmaStart = 0`, `dmaBlocks = 0`, `readBytes = 0`: `pos = 0`,
     `freeBytes = (256 - 2) * 2048 = 520,192` bytes (254 blocks, all contiguous in `len0`, with `len1 = 0`).
   - With `dmaBlocks = 254` and `readBytes = 0`: `inFlightBlocks = 256`, yielding `freeBytes = 0` (`len0 = 0`, `len1 = 0`).
   - Whenever `freeBytes > buf->size - pos`, `dest0 = buf->data + pos` receives `len0 = buf->size - pos` up to the tail
     of the ring and `dest1 = buf->data` receives the wrapped remainder `len1 = freeBytes - (buf->size - pos)`.

Proof: `src/movie/videodec.c`, `viBufCreate()`, `viBufReset()`, `viBufBeginPut()`, `viBufEndPut()`, `viBufAddDMA()`, `viBufStopDMA()`; `src/sdk/libmpeg/mpeg_stream.c`, `_clearOnce()`; `src/sdk/libmpeg/mpeg_sequence.c`, `_initSeq()`, `_setDefaultQM()`; `src/sdk/libmpeg/mpeg_picture.c`; `src/sdk/libmpeg/mpeg_slice.c`; `src/sdk/libmpeg/mpeg_motion.c`; `src/sdk/libmpeg/mpeg_dma.c`, `_initRefImages()`, `_doMC()`, `_pictureData0()`, `_slice0()`; `src/sdk/libipu/libipu.c`, `sceIpuStopDMA()`, `sceIpuRestartDMA()`; `src/lib/libmpeg/mm.s`; `include/sdk/mpeg_decode.h`, `include/system/ee_hw_regs.h`, `include/movie/movie_decoder.h`.
