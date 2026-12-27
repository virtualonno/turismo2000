# Movie player

`tmpMpeg` (`src/movie/tmpmpeg.cpp`) plays both the startup attract movie (`\MOVIE\GT2K45.PSS;1`, foreground mode with
audio, invoked by `playAttractMovie()` in `src/menu/attract_movie.cpp`) and the looping menu background
(`\MOVIE\TOPBG45.PSS;1`, background mode without audio, owned by `MenuMovie` in `src/menu/menu_movie.cpp`). Every
playback session allocates one contiguous `MOVIE_BUFFERS_SIZE = 0xc1ec80`-byte (12,708,992-byte) EE memory block via
`malloc()`, wraps it in a temporary `pdistd::Allocator(0)`, and carves out all ring buffers, `mpegWork` (`0x17bd00` B),
five output pictures, and two 16 KiB (`16384` B) kernel thread stacks (`defStack` and `videoDecStack`).

## Buffer budgets and two-thread playback pipeline

| Buffer / ring | Location | Size (B) | Granularity / owner |
| --- | --- | ---: | --- |
| `CdvdStream` IOP ring | IOP heap | `80 × 2048` (+64 B align) | 80 sectors (`RING_SECTORS`), read in 32-sector (`65,536` B) chunks |
| `ReadBuf` | EE (`0xc1ec80` block) | `327,680` (`0x50000`) | Demultiplexed by `sceMpegDemuxPssRing()` |
| `ViBuf` data + tags | EE (`0xc1ec80` block) | `256 × 2048` + `257 × 16` | Compressed video ring fed to IPU ([MPEG and IPU](mpeg-and-ipu.md)) |
| `AudioDec` EE ring | EE (`0xc1ec80` block) | `49,152` (`0xc000`) | Demuxed PCM after 40-byte `SShd`/`SSbd` header |
| `AudioDec` IOP ring | IOP heap | `24,576` (`0x6000`) | SPU2 AutoDMA ring fed in 512-byte blocks (`audioDecSendToIOP()`) |
| `VoBuf` pictures + tags | EE (uncached alias) | `5 × 720 × 480 × 4` + tags | Decoded RGBA32 frames ([movie display](movie-display.md)) |

```mermaid
sequenceDiagram
  participant Caller as playAttractMovie() / MenuMovie::open()
  participant Main as tmpMpeg::mainThread (16 KiB stack)
  participant Dec as videoDecMain (16 KiB stack)
  participant Demux as sceMpegDemuxPssRing -> callbacks
  participant Disp as displayMpegPath3 / Path2

  Caller->>Main: tmpMpeg::play(repeat) -> startMainThread() -> WaitSema(startSema)
  Main->>Main: CdvdStream::start() -> beginPlayback() [init display, videoDec, audioDec, register videoCallback/pcmCallback]
  Main->>Dec: startDecoderThread() + SignalSema(startSema)
  loop playStream() while remaining > 4 && state != VIDEO_DEC_END
    Main->>Main: if unread > 0 && readBufBeginPut() >= 65536 -> sceCdStRead(32 sectors)
    Main->>Dec: foreground: yieldToDecoderThread(); background: SleepThread() until MenuMovie wakes
    Main->>Demux: readBufBeginGet() -> sceMpegDemuxPssRing()
    Demux->>Dec: videoCallback() -> ViBuf; optional pcmCallback() -> AudioDec
    opt !started && voBufIsFull() && (!audio || audioDecIsPreset())
      Main->>Disp: optional audioDecStart() -> display->start(1)
    end
  end
  Main->>Main: videoDecFlush() -> display->stop() -> audioDecReset() -> endPlayback()
```

In foreground mode (`tmpMpeg::Foreground`), `play()` opens controller port `(0, 0)` directly with `scePadPortOpen()`,
`playStream()` aborts on Circle or Cross (`BUTTON_CIRCLE | BUTTON_CROSS`), and `play()` blocks on `exitSema` until
playback finishes. In background mode (`tmpMpeg::Background`), `play()` returns as soon as `startSema` signals, and
each menu frame calls `tmpMpeg::wake()` to step decoding incrementally.

## Worked disc-read and IOP audio transfer boundary traces

1. **`ReadBuf` 32-sector read threshold (`tmpMpeg::playStream()`, `readBufBeginPut()`, `readBufEndPut()`):**
   `READ_SECTORS * CdvdStream::SECTOR_SIZE = 32 * 2048 = 65536` bytes.
   - With `unread > 0` and `readBufBeginPut()` returning `65535` free bytes, `65535 >= 65536` is false and `sceCdStRead()`
     is skipped.
   - At `65536` free bytes, `sceCdStRead(32, destination, 1, &error)` executes. If it returns `31` sectors, `nread` converts to
     `31 * 2048 = 63488` bytes, `readBufEndPut()` advances `put` and `count` by `63488`, and `unread` decreases by
     `63488`.
2. **512-byte IOP audio transfer granularity (`audioDecSendToIOP()`, `src/movie/movie_audio_transfer.c`):**
   - While `dec->state == AUDIO_HEADER` (fewer than 40 header bytes accumulated in `audioDecEndPut()`),
     `audioDecSendToIOP()` returns `0` immediately without reading `dec->count`.
   - In `AUDIO_PRESET`, with ample IOP space (`len0 >= 512`) and `dec->count = 1023` queued EE bytes,
     `available = (1023 / 512) * 512 = 512` bytes. `sendToIOP2area()` transfers those `512` bytes via `sendToIOP()`
     (`FlushCache(0)` + `sceSifSetDma` spin), leaving `dec->count = 511` bytes. On the next call, `511 / 512 = 0`
     falls below the `512`-byte threshold and sends nothing until more PCM arrives.
   - Once `dec->iopTotal >= dec->iopSize` (`24576`), `audioDecIsPreset()` returns `1`, permitting `playStream()` to
     call `audioDecStart()` (`rSpuAutoDMAWrite` with `iopSize / 512 * 512`) once `voBufIsFull()` is also true.

Proof: `src/menu/attract_movie.cpp`, `playAttractMovie()`; `src/menu/menu_movie.cpp`, `MenuMovie::open()`; `src/movie/tmpmpeg.cpp`, `tmpMpeg::allocateBuffers()`, `tmpMpeg::play()`, `tmpMpeg::beginPlayback()`, `tmpMpeg::playStream()`, `tmpMpeg::mainThread()`; `src/movie/cdvd_stream.cpp`, `CdvdStream::open()`, `CdvdStream::start()`; `src/movie/movie_demux.c`, `videoCallback()`, `pcmCallback()`, `readBufBeginPut()`, `readBufEndPut()`, `audioDecEndPut()`, `audioDecIsPreset()`, `audioDecStart()`; `src/movie/movie_audio_transfer.c`, `audioDecSendToIOP()`, `iopGetArea()`, `sendToIOP2area()`; `src/movie/videodec.c`, `videoDecMain()`; `include/movie/movie_player.h`, `include/movie/movie_decoder.h`, `include/movie/cdvd_stream.h`.
