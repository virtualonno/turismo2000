# Movie display

Decoded RGBA32 frames land in the five-picture output queue `g_mpegVoBuf` (`0x0029bc28` in `src/data/mpeg_video.c`:
5 × `720 × 480 × 4 = 1,382,400`-byte uncached pictures plus five `VoTag` descriptors each carrying two prebuilt GIF
display lists `lists[0]` and `lists[1]`). Two subclasses of `displayMpeg` (`src/data/movie_vtables.c`, 9-slot vtables)
consume `g_mpegVoBuf` differently: foreground `displayMpegPath3` (`src/boot/display_mpeg_path3.cpp`) drives GIF DMA
directly from a VBlank interrupt handler, whereas background `displayMpegPath2` (`src/boot/display_mpeg_path2.cpp`)
hands decoded picture pointers to `MenuMovie` (`src/boot/menu_movie.cpp`) for menu texture upload. Note that `Path3`
and `Path2` here refer to PlayStation 2 GS GIF hardware paths, not PGL's `PGL_VIF_PATH` (0) / `PGL_GIF_PATH` (1).

## Foreground (`displayMpegPath3`) vs background (`displayMpegPath2`) paths

```mermaid
sequenceDiagram
  participant Dec as videoDecMain (decoder thread)
  participant Q as g_mpegVoBuf (0x0029bc28, 5 pictures)
  participant P3 as displayMpegPath3 (VBlank + GIF DMA ISR)
  participant P2 as displayMpegPath2 + MenuMovie (menu frame)

  Dec->>Q: voBufGetData() -> sceMpegGetPicture() -> voBufIncCount() [fields=2, count++]
  alt Foreground (GT2K45.PSS)
    P3->>Q: handleMovieVblank() samples GS_CSR FIELD -> voBufGetTag()
    Note over P3: FIELD=0 & fields==2 -> send lists[1], fields=1; FIELD=1 & fields==1 -> send lists[0], fields=0, pending=1
    P3->>Q: handleMovieDmaDone() [if active && pending] -> voBufDecCount() [count--, iWakeupThread(decoder)]
  else Background (TOPBG45.PSS)
    P2->>Q: displayMpegPath2::getPicture() -> EE_PHYSICAL(voBufGetOutputData()) + wakeDecoderThread()
    P2->>P2: MenuMovie::upload() [45x30 loop, uploads 40x14 = 560 blocks (573,440 B)]
    P2->>Q: displayMpegPath2::releasePicture() -> voBufDecCount()
  end
```

- **Foreground prebuilt field chains (`displayMpegPath3`):** `tmpMpeg::beginPlayback()` disables `PGL_VIF_PATH`, builds
  two GIF chains per picture via `makeDisplayTags()` (`src/boot/videodec.c`) — `lists[0]` (field 0: uploads all 45×30
  16×16 RGBA macroblocks via 64-quadword `PGL_DMA_REF` tags, then runs a half-height shrink sprite and filtered display
  sprite) and `lists[1]` (field 1: skips the macroblock upload and shifts the source texture origin by 16 UV subpixels
  for the alternate field). `displayMpegPath3::init()` installs `handleMovieVblank()` on `EE_INTERRUPT_VBLANK` and
  `handleMovieDmaDone()` on `PGL_CHANNEL_GIF`.
- **Background menu texture (`displayMpegPath2`, `MenuMovie`, `MpegImage`, `RulerMpeg`):** `displayMpegPath2::start()`
  sets `g_movieTextureStarted = 1`. Each menu frame, `MenuMovie` acquires the oldest decoded picture via
  `getPicture()` (returning `0` before `start()`, while still calling `wakeDecoderThread()`), uploads the visible
  region into a 640×224 `PGL_PSMCT32` `BackgroundSurface` in `MenuMovie::upload()`, draws through `MpegImage`
  (`src/boot/mpeg_image.cpp`) and `RulerMpeg` (`src/boot/ruler_mpeg.cpp`), and releases the queue slot via
  `releasePicture()`.

## Worked VBlank parity and menu upload boundary traces

1. **Foreground VBlank field parity (`handleMovieVblank()`, `handleMovieDmaDone()`):** assume `display->active == 1`,
   `display->pending == 0`, and the oldest queued picture has `picture->fields == 2` (set by `voBufIncCount()`):
   - **VBlank arrives with `FIELD == 1`:** the `else if (!field)` branch is skipped and `else if (picture->fields == 1)`
     is false (`2 != 1`). Nothing is submitted; `fields` stays `2`.
   - **Next VBlank arrives with `FIELD == 0`:** `picture->fields == 2` matches; `pglSetDisplayBuffer(frame[0], ...)`
     and `pglSendDmaChain(PGL_CHANNEL_GIF, lists[1])` execute, setting `picture->fields = 1` (leaving `pending == 0`,
     so `handleMovieDmaDone()` does not decrement `g_mpegVoBuf.count`).
   - **Next VBlank arrives with `FIELD == 1`:** `picture->fields == 1` matches; `pglSetDisplayBuffer(frame[1], ...)`
     and `pglSendDmaChain(PGL_CHANNEL_GIF, lists[0])` execute, setting `picture->fields = 0` and `display->pending = 1`.
   - **GIF DMA completion (`handleMovieDmaDone()`):** because `active && pending` is now true, `voBufDecCount()`
     decrements `g_mpegVoBuf.count`, wakes the decoder thread (`iWakeupThread(g_videoDecThread)`), and clears
     `pending = 0`.
   - **Empty queue while active:** when `voBufGetTag()` returns `0`, `handleMovieVblank()` increments `display->missed`.
2. **Background menu cropping (`MenuMovie::upload()`, `src/boot/menu_movie.cpp`):** `TaikenSequence` opens
   `TOPBG45.PSS` with `pictureWidth = 640` and `pictureHeight = 224` while the MPEG stream decodes 720×480 (45×30
   macroblocks). The nested loop runs `x = 0..44` and `y = 0..29`, advancing `block += 16 * 16 * 4` (1,024 bytes) on
   **every** iteration, but calling `pglWritePixels()` only when `x * 16 < 640` (`x = 0..39`, 40 columns) and
   `y * 16 < 224` (`y = 0..13`, 14 rows):
   - Total uploaded macroblocks: `40 × 14 = 560` blocks (`560 × 1024 = 573,440` bytes).
   - At `x = 40` (`40 * 16 = 640`, not `< 640`) or `y = 14` (`14 * 16 = 224`, not `< 224`), `block` still advances by
     1,024 bytes to stay aligned with the 30-row column stride, while no `pglWritePixels()` packet is emitted.

Proof: `src/boot/display_mpeg_path3.cpp`, `handleMovieVblank()`, `handleMovieDmaDone()`, `displayMpegPath3::init()`, `displayMpegPath3::start()`; `src/boot/display_mpeg_path2.cpp`, `displayMpegPath2::getPicture()`, `displayMpegPath2::releasePicture()`, `displayMpegPath2::start()`; `src/boot/tmpmpeg.cpp`, `tmpMpeg::beginPlayback()`; `src/boot/menu_movie.cpp`, `MenuMovie::open()`, `MenuMovie::upload()`; `src/boot/taiken_sequence.cpp`; `src/boot/mpeg_image.cpp`; `src/boot/ruler_mpeg.cpp`; `src/boot/videodec.c`, `voBufIncCount()`, `voBufGetTag()`, `voBufDecCount()`, `makeDisplayTags()`; `include/movie_player.h`, `include/movie_decoder.h`, `include/menu_movie.h`; `src/data/mpeg_video.c`, `g_mpegVoBuf`; `src/data/movie_vtables.c`.
