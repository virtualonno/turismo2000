# Banks, sequencer, and stream

Three distinct audio data sources run through the sound subsystem: relocated SPU2 instrument and engine sample banks
(`INST`/`ENGN`), the 16-track menu music sequencer (`SEQG`), and the IOP-streamed race music file (`\RACE.PCM;1`).
`src/app/sound_banks.cpp`, `src/sound/bank_upload.c`, `src/sound/sequencer.c`, `src/sound/sound_voice_params.cpp`,
`src/sdk/libsdr/sound_command.c`, and `src/sdk/libsdr/sound_rpc.c` own bank loading, playback scheduling, and IOP RPC commands
(`include/sound/game_sound.h`, `include/sound/sound_driver.h`, `include/sound/cd_stream.h`, `include/sound/spu2_remote.h`).

## Startup uploads, menu sequencer, and CD stream separation

`initializeSound()` (`src/app/sound_banks.cpp`) initializes the sound driver and sequencer at 60 Hz, enables
`REVERB_STUDIO_C` at volume `(4095, 4095)`, reserves a `0x8000`-byte EE header buffer via `setSoundBankMemory()`, loads
three instrument banks (`sound/se01.ins`, `sound/sys.ins`, `sound/menu.ins`), loads and relocates `sound/menu.seq`, and
loads 12 engine/exhaust banks (`g_engineSoundPaths`, 6 cars × 2, `src/app/sound_banks.cpp`). In parallel, it locates `\RACE.PCM;1` with `sceCdSearchFile()`, initializes
`CDSTREAM.IRX`, and configures a `0x80000`-byte IOP stream buffer (separate from the movie player's `0x6000`-byte
AutoDMA audio ring).

```mermaid
flowchart TD
  I["initializeSound() [60 Hz, 0x8000 B EE bank header pool]"] --> B["loadSoundBank() -> relocateInstrumentBank() / relocateEngineBank() -> uploadSoundSamples()"]
  B --> U["sceSifAllocIopHeap(align64) -> sceSifSetDma() wait -> SPU2_WRITE -> SPU2_WAIT_TRANSFER -> free IOP"]
  M["playMenuMusic(0) -> openSequence() -> playSequence()"] --> SEQ["updateSequencer() -> stepSequenceTracks() [16 tracks] -> startSequenceNote() -> playSoundVoice()"]
  R["playRaceMusic(0) -> openCdStream(size - 38400, sector) [0x1009] -> playCdStream(0) [0x1010]"] --> CDS["CDSTREAM.IRX [0x80000 B IOP stream buffer]"]
```

- **Bank relocation and EE memory compaction (`loadSoundBankFile()`):** reads each bank from `GT2K.VOL` into a
  temporary 512 KiB stack buffer (`0x80000 + 64`), relocates it for `g_nextSampleAddress`, copies only the compact
  `headerSize` prefix into `g_soundBankMemory` (re-relocating in place), uploads `sampleSize` ADPCM bytes into SPU2 RAM
  via `uploadSoundSamples()`, and advances `g_nextSampleAddress` by `(sampleSize + 63) & ~63`.
- **Race CD stream (`playRaceMusic()` in `src/app/sound_banks.cpp` -> `openCdStream()` / `playCdStream()` / `stopCdStream()` in `src/sdk/libsdr/sound_rpc.c` -> `src/iop/cdstream/cdstream.c`):** sends `CD_STREAM_OPEN` (`0x1009`) with
  `g_raceMusicFile[0].size - 38400` and `sector`, sets stream volume to `SOUND_VOLUME_MAX`, and sends `CD_STREAM_PLAY`
  (`0x1010`). `stopRaceMusic()` sends `CD_STREAM_STOP` (`0x1011`). On the IOP side, `CDSTREAM.IRX`
  (`src/iop/cdstream/cdstream.c`) serves RPC server `0x32303030` across `cdStreamMainThread()`, `cdStreamRpcThread()`,
  and `cdStreamReadThread()`, driving a double-buffered looping `sceSdBlockTrans` ring refilled in half-buffer
  `sceCdRead()` chunks on each `cdStreamSdTransCallback()` wakeup ([executables and IOP drivers](../history.md)).
- **Volume fades (`startVolumeFade()`, `stepVolumeFade()`):** `updateSequencer()` advances both per-sequence and global
  fades. Because `stepVolumeFade()` tests `fade->remainder < 0` instead of `fade->error < 0`, non-divisible fades
  discard the division remainder ([findings.md](../findings.md)).

## Worked sequencer tempo and sample upload traces

1. **Sequencer tick accumulator (`openSequence()`, `updateSequencer()`, `stepSequenceTracks()`):** at
   `g_sequencer.rate = 60` updates/s and 480 ticks per quarter note:
   - `sequence->step = 480000000 / 60 = 8000000` microseconds-per-quarter-note budget per update, and `sequence->time`
     starts at `8000000`.
   - At `sequence->tempo = 500000` (120 BPM), the `while (sequence->time > 0)` loop increments `sequence->ticks` 16
     times (`8000000 - 16 * 500000 = 0`), exits at `time == 0`, and adds `sequence->step` back (`time = 8000000`).
   - In `stepSequenceTracks()`, `track->delay -= 16`: a track with initial delay `16` reaches `0 <= 0` and dispatches
     its command on this update; delay `17` decrements to `1 > 0` and waits until the next frame.
2. **IOP sample upload rounding (`uploadSoundSamples()`, `src/sound/bank_upload.c`):**
   - `size == 0`: returns immediately before calling `sceSifAllocIopHeap()`.
   - `size == 65`: allocates `(65 + 63) & ~63 = 128` bytes on the IOP heap, transfers exactly `65` bytes via
     `sceSifSetDma`, waits for completion (`sceSifDmaStat(id) >= 0`), issues `SPU2_SET_TRANSFER_ADDRESS`,
     `SPU2_SET_TRANSFER_MODE(0)`, `SPU2_WRITE(buffer, 65)`, `SPU2_WAIT_TRANSFER(1)`, and frees the 128-byte IOP buffer.

Proof: `src/app/sound_banks.cpp`, `initializeSound()`, `playRaceMusic()`, `stopRaceMusic()`, `playMenuMusic()`, `stopMenuMusic()`, `playMenuSound()`; `src/sound/bank_upload.c`, `startVolumeFade()`, `stepVolumeFade()`, `uploadSoundSamples()`, `relocateInstrumentBank()`, `getNotePitch()`; `src/sound/sequencer.c`, `relocateEngineBank()`, `relocateSequenceBank()`, `openSequence()`, `stepSequenceTracks()`, `updateSequencer()`; `src/sound/sound_voice_params.cpp`, `loadSoundBankFile()`, `loadSoundBank()`; `src/sdk/libsdr/sound_command.c`, `setCdStreamCallback()`; `src/sdk/libsdr/sound_rpc.c`, `openCdStream()`, `playCdStream()`, `stopCdStream()`; `include/sound/game_sound.h`, `include/sound/sound_driver.h`, `include/sound/cd_stream.h`, `include/sound/spu2_remote.h`.
