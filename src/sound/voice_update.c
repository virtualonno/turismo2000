/* Per-tick SPU2 voice update loop, sequence stop cleanup, and stereo panning. */

#include "sound_driver.h"
#include "spu2_remote.h"

unsigned int g_soundUpdateCount = 0;

/* Unlinks a sequence and clears any sequencer slots still referencing it. */
void stopSequence(struct Sequence *sequence)
{
    struct SeqSlot *slot;
    int i;

    unlinkSequence(sequence);
    slot = g_sequencer.slots;
    for (i = SEQ_SLOT_COUNT - 1; i >= 0; --i, ++slot) {
        if (slot->sequence == sequence)
            slot->sequence = 0;
    }
}

/* Runs updateSoundVoices once the sound driver has been initialized. */
void updateVoicesIfEnabled(void)
{
    if (g_soundInitialized)
        updateSoundVoices();
}

/* Polls SPU2 key status, reclaims ended voices, and flushes pending key-off,
   packed voice attributes, key-on (ordered for retriggers), and reverb masks. */
void updateSoundVoices(void)
{
    struct SoundVoiceState *state = &g_soundVoiceState;
    struct SoundVoice *voice;
    signed char status[128], *s;
    struct Spu2VoiceAttributes attributes[2 * SOUND_VOICE_COUNT];
    unsigned int changed = 0, off = 0, on = 0, bit;
    int i;

    ++g_soundUpdateCount;
    voice = state->voices;
    bit = 1;
    sceSpu2Remote(1, SPU2_GET_KEY_STATUS, status);
    s = status;
    do {
        if (voice->lock != VOICE_CHANGING) {
            if (voice->playing && !voice->start) {
                int playing = 1;
                if (*s == SPU2_KEY_ON_SILENT || !*s)
                    playing = 0;
                if (!playing || voice->position > voice->length) {
                    voice->playing = 0;
                    voice->stop = 1;
                    if (voice->state == VOICE_IN_USE) {
                        if (voice->handle)
                            *voice->handle = -1;
                        voice->handle = 0;
                        voice->state = VOICE_FREE;
                    }
                }
            }
            if (voice->stop) {
                if (voice->keyed) {
                    voice->keyed = 0;
                    off |= bit;
                }
                voice->stop = 0;
            }
            if (voice->changed)
                changed |= bit;
            if (voice->start) {
                if (voice->keyed)
                    off |= bit;
                voice->keyed = 1;
                on |= bit;
                voice->playing = 1;
                voice->start = 0;
            }
        }
        if (voice->playing) {
            ++voice->age;
            if (voice->length)
                voice->position += voice->pitch;
        }
        ++s;
        ++voice;
        bit <<= 1;
    } while ((int)s < (int)(status + SOUND_VOICE_COUNT));
    if (off)
        sceSpu2Remote(1, SPU2_SET_KEY, 0, off);
    for (voice = state->voices, bit = 1, i = 0; changed; ++voice, changed >>= 1, bit <<= 1) {
        if (changed & 1) {
            unsigned char flags = voice->changed;
            unsigned int mask = 0;
            voice->changed = 0;
            attributes[i].voices = bit;
            if (flags & VOICE_CHANGED_PITCH) {
                /* At pitch 4096 the chip plays 48,000 samples a second, the driver 44,100. */
                attributes[i].pitch = voice->pitch * (4096 * 441 / 480) / 4096;
                mask |= SPU2_VOICE_PITCH;
            }
            if (flags & VOICE_CHANGED_VOLUME) {
                attributes[i].left = voice->volume.channel.left;
                attributes[i].right = voice->volume.channel.right;
                mask |= SPU2_VOICE_LEFT | SPU2_VOICE_RIGHT;
            }
            if (flags & VOICE_CHANGED_SAMPLE) {
                mask |= SPU2_VOICE_ADDRESS | SPU2_VOICE_ENVELOPE_LOW | SPU2_VOICE_ENVELOPE_HIGH;
                attributes[i].address = voice->sampleAddress << 3;
                attributes[i].envelopeLow = voice->envelope.half.low;
                attributes[i].envelopeHigh = voice->envelope.half.high;
            }
            attributes[i++].mask = mask;
        }
    }
    if (i) {
        sceSpu2Remote(1, SPU2_SET_VOICE_COUNT, i);
        sceSpu2Remote(1, SPU2_SET_VOICES, attributes);
    }
    if (on)
        sceSpu2Remote(1, SPU2_SET_KEY, 1, on);
    if (state->updateReverb) {
        int j;
        unsigned int reverb = 0;
        for (voice = state->voices, bit = 1, j = SOUND_VOICE_COUNT - 1; j >= 0;
             --j, ++voice, bit <<= 1)
            if (voice->reverb)
                reverb |= bit;
        sceSpu2Remote(1, SPU2_SET_REVERB_VOICES, 1, reverb);
        sceSpu2Remote(1, SPU2_SET_REVERB_VOICES, 0, ~reverb);
        state->updateReverb = 0;
    }
}

/* Splits a volume level into left and right channels using the quarter-sine pan table. */
void panSoundVolume(union SoundVolume *volume, int level, int pan)
{
    volume->channel.left = level * g_soundPanTable[127 - pan] >> 14;
    volume->channel.right = level * g_soundPanTable[pan] >> 14;
}
