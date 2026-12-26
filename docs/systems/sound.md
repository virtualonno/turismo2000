# Sound

The EE sound driver schedules **24 voices** (`SOUND_VOICE_COUNT = 24`, 44 bytes per `SoundVoice` in
`g_soundVoiceState`, `include/sound_driver.h`) and forwards batched updates to `RSPU2DRV.IRX` on the IOP through
`sceSpu2Remote()` (`src/boot/sound_rpc.c`, `include/spu2_remote.h`). One car can occupy up to eight voices simultaneously
(two cross-fading engine loops, two exhaust loops, plus turbo, kerb, squeal, and off-road effects), so the allocator
arbitrates voice theft by unsigned byte priority, where smaller numbers have higher priority. The driver computes pitch
for 44,100 Hz samples while the SPU2 plays at 48,000 Hz.

## Ownership and per-frame dispatch order

| Component | Units | Role |
| --- | --- | --- |
| Per-car spatialization | `src/boot/race_entry.cpp`, `src/boot/entry_sound.cpp` | Camera-space distance, pan, Doppler pitch, priority, and impact triggers |
| Voice allocation & control | `src/boot/sound_voice.s` | Hand-written 24-voice scanner (`allocateSoundVoice()`) and handle mutators |
| Effects & banks | `src/boot/sound_voice_params.cpp`, `src/boot/sound_banks.cpp` | Sustained effect voices, one-shot samples, and bank memory |
| Engine loops & sequencer | `src/boot/sequencer.c` | Dual-channel RPM cross-fade and 16-track music sequencer |
| SPU2 RPC batching | `src/boot/voice_update.c`, `src/boot/sound_rpc.c` | Key status poll, key-off, packed attribute send, key-on, and reverb masks |

In `runFrameThread()` (`src/boot/game_object.cpp`), `updateSequencer()` and `updateVoicesIfEnabled()` execute at the
**start** of each frame, **before** `g_frameObject->update()` calls `RaceEntryCar::updateSound()`. Car sound mutations
written during frame $n$ therefore reach the SPU2 on frame $n + 1$'s `updateSoundVoices()`.

```mermaid
sequenceDiagram
  participant Frame as runFrameThread()
  participant Driver as updateVoicesIfEnabled() -> updateSoundVoices()
  participant IOP as RSPU2DRV.IRX (sceSpu2Remote)
  participant Race as RacePS2Festival::update() -> RaceEntryCar::updateSound()

  Frame->>Driver: start of frame (if g_soundInitialized)
  Driver->>IOP: SPU2_GET_KEY_STATUS (0x6418) -> 24-byte status
  Note over Driver: scan 24 unlocked SoundVoice records -> build off, changed, on masks
  opt off != 0
    Driver->>IOP: SPU2_SET_KEY (0x0005, 0, off)
  end
  opt changed count i > 0
    Driver->>IOP: SPU2_SET_VOICE_COUNT (0x1030, i)
    Driver->>IOP: SPU2_SET_VOICES (0x7600, attributes[0..i-1])
  end
  opt on != 0
    Driver->>IOP: SPU2_SET_KEY (0x0005, 1, on)
  end
  opt state->updateReverb != 0
    Driver->>IOP: SPU2_SET_REVERB_VOICES (0x000b, 1, reverb) + (0, ~reverb)
  end
  Frame->>Race: later in same frame: EntrySound::update() mutates handles for next frame
```

## Voice handles, theft, and retrigger ordering

Owners retain a `signed char` voice handle (`-1` when unbound) whose address is stored inside `SoundVoice::handle`.
`allocateSoundVoice()` (`src/boot/sound_voice.s`) scans forward past `lastVoice` (stride 44 bytes via `(4i + i) * 8 + 4i`),
skipping locked voices. When no voice is idle, a second pass steals an unlocked voice whose priority byte is `>=` the
request (among equal priorities preferring silent, else oldest; across distinct priorities preferring the later-found
candidate), writes `-1` to the evicted owner's handle, and returns the locked voice index.

- **Conditional RPC sends:** `updateSoundVoices()` always begins with `SPU2_GET_KEY_STATUS` (`0x6418`), but skips
  `SPU2_SET_KEY` (`0x0005`) when its mask is zero and skips both `SPU2_SET_VOICE_COUNT` (`0x1030`) and `SPU2_SET_VOICES`
  (`0x7600`) when no voice has `changed != 0`.
- **44,100 to 48,000 Hz pitch scaling:** when `VOICE_CHANGED_PITCH` is set, `updateSoundVoices()` scales pitch as
  `voice->pitch * (4096 * 441 / 480) / 4096`. Because integer `4096 * 441 / 480 = 3763`, pitch `4096` sends `3763`.

## Worked spatialization, priority-wrap, and retrigger traces

1. **Non-primary car at distance 16, lateral +8, pitch 1.25 (`EntrySound::update()`, `src/boot/entry_sound.cpp`):**
   viewing from inside another car (`viewKind != VIEW_OUTSIDE`, so `range = 8.0f`, `primary = 0`):
   - `pan = 8 / 16 = 0.5`; `gain = 8 / 16 = 0.5`.
   - `leftGain = (0.5 + 1.0) * 0.5 * 0.5 = 0.375`; `rightGain = (1.0 - 0.5) * 0.5 * 0.5 = 0.125`.
   - Clamped to `[-1, 1]` and halved: `left = 0.1875`, `right = 0.0625`.
   - Scaled by `g_litFullVolume = 16383.0f` for a full-volume sustained effect: left `3,071`, right `1,023`.
   - Engine receives priority `16 * 6 = 96`, exhaust `97`, both with `toSpuPitch(1.25f) = 5120`.
2. **Opposite pan channels for sustained effects vs impacts:** at `pan = +1.0`, sustained sounds compute
   `leftGain = gain` and `rightGain = 0.0`. Impact playback converts the same `pan` to `position = 127` and calls
   `panSoundVolume()` (`src/boot/voice_update.c`), reading `g_soundPanTable[127 - 127] = 0` for left and
   `g_soundPanTable[127] = 16384` for right (`>> 14`), giving zero left and full level right ([findings.md](../findings.md)).
3. **Unsigned byte priority wrap at distance 42:** `priority = 42 * 6 = 252`. Engine (`252`), exhaust (`253`), turbo
   (`254`), and kerb (`255`) remain low-priority, whereas squeal (`252 + 4 = 256 -> 0`) and off-road (`252 + 5 = 257 -> 1`)
   wrap to the highest priorities before engine wraps at distance 43 (`258 -> 2`) ([findings.md](../findings.md)).
4. **Retriggering voice 3 in both key masks:** stealing an already-keyed, unlocked voice 3 sets `start = 1` and
   `changed = 7` (`PITCH | VOLUME | SAMPLE`). `updateSoundVoices()` sets `bit = 1 << 3 = 0x08` in **both** `off` and
   `on`, sending `SPU2_SET_KEY(0, 0x08)`, then `SPU2_SET_VOICES` with `voices = 0x08`, `mask = 0x60093`, and scaled
   pitch `3763` (for input `4096`), then `SPU2_SET_KEY(1, 0x08)`.

Proof: `src/boot/game_object.cpp`, `runFrameThread()`; `src/boot/race_festival.cpp`; `src/boot/race_entry.cpp`, `RaceEntryCar::updateSound()`; `src/boot/entry_sound.cpp`, `EntrySound::update()`, `toSpuVolume()`, `toSpuPitch()`; `src/boot/sequencer.c`, `updateEngineSound()`, `setEngineSoundPriority()`, `playSoundVoice()`; `src/boot/sound_voice.s`, `allocateSoundVoice()`, `startSoundVoice()`, `setVoicePriority()`; `src/boot/sound_voice_params.cpp`, `updateEffectVoice()`, `playSoundEffect()`, `playSoundSample()`; `src/boot/voice_update.c`, `updateVoicesIfEnabled()`, `updateSoundVoices()`, `panSoundVolume()`; `src/boot/sound_rpc.c`, `sceSpu2Remote()`; `include/entry_sound.h`, `include/sound_driver.h`, `include/spu2_remote.h`.
