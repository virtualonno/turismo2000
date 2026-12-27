/* SPU2 sound driver and sequence player: manages engine-sound crossfades, relocates sound banks, schedules MIDI-like tracks, and updates active voices. */
#include "c_library.h"
#include "ee_kernel_calls.h"
#include "sound_driver.h"
#include "spu2_remote.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

int g_soundInitialized = 0;
int g_sequencerInitialized = 0;

static unsigned char g_spu2StartupData[24];

/* A track command is a note with velocity and duration, a pitch bend, a loop with
   a short count, or one of the numbered commands. The delay to the next command
   follows it. */
#define SEQ_CMD_NOTE            0x80
#define SEQ_CMD_NOTE_MASK       0x7f
#define SEQ_CMD_PITCH           0x40
#define SEQ_CMD_PITCH_MASK      0x3f
#define SEQ_CMD_SHORT_LOOP      0x20
#define SEQ_CMD_SHORT_LOOP_MASK 0x1f
#define SEQ_VLQ_MORE            0x80
#define SEQ_VLQ_DATA_MASK       0x7f
#define SEQ_OP_END              0
#define SEQ_OP_LOOP_BEGIN       1
#define SEQ_OP_LOOP_END         2
#define SEQ_OP_PROGRAM          3
#define SEQ_OP_VOLUME           4
#define SEQ_OP_PAN              5
#define SEQ_OP_TEMPO            6
#define SEQ_LOOP_INFINITE       255

/* Reads a number of 7-bit groups, the highest first. */
#define SEQ_READ_VLQ(p, value) do { \
    if (((value) = *(p)++) & SEQ_VLQ_MORE) { \
        int b; \
        (value) &= SEQ_VLQ_DATA_MASK; \
        do { \
            int high = (value) << 7; \
            b = *(p)++; \
            (value) = high + (b & SEQ_VLQ_DATA_MASK); \
        } while (b & SEQ_VLQ_MORE); \
    } \
} while (0)

void setEngineSoundPitch(struct EngineSoundState *sound, int channel, int rpm, int smooth);
void setEngineSoundVolume(struct EngineSoundState *sound, int channel, int rpm, int smooth);
void linkSequence(struct Sequence *sequence);
void updateSequenceVolumes(struct Sequence *sequence);
void startSequenceNote(struct Sequence *sequence, struct SeqTrack *track, int note, int velocity,
                       int duration);
void stepSequenceTracks(struct Sequence *sequence);
void updateSequenceVoices(void);

/* With smooth set, the pitch at most doubles or halves in one update. */
void setEngineSoundPitch(struct EngineSoundState *sound, int channel, int rpm, int smooth)
{
    struct EngineSoundSample *sample = &sound->samples[sound->channels[channel].sample];
    unsigned int pitch = sample->multiplier * rpm / sample->divisor;

    pitch = (pitch * sound->pitchScale) >> 12;
    if (!pitch)
        pitch = 1;
    if (smooth) {
        unsigned int oldPitch = sound->channels[channel].pitch;

        if (pitch > oldPitch * 2)
            pitch = oldPitch * 2;
        else if (pitch < oldPitch / 2)
            pitch = oldPitch / 2;
    }
    sound->channels[channel].pitch = pitch;
}

/* With smooth set, a volume moves by at most 0x1000 in one update. */
void setEngineSoundVolume(struct EngineSoundState *sound, int channel, int rpm, int smooth)
{
    struct EngineSoundSample *sample = &sound->samples[sound->channels[channel].sample];
    int other = sound->channels[(channel + 1) & 1].sample;
    unsigned int gain = SOUND_VOLUME_UNIT;
    int left, right;

    if (other >= 0) {
        struct EngineSoundSample *next = &sound->samples[other];
        if (rpm < sample->low)
            gain = ((rpm - next->high) << 14) / (sample->low - next->high);
        else if (rpm > sample->high)
            gain = ((next->low - rpm) << 14) / (next->low - sample->high);
    }
    /* A quarter sine wave keeps the two samples together equally loud. */
    gain = (g_soundSineTable[(gain >> 4) & 0xfff] * SOUND_VOLUME_MAX) >> 12;
    gain = (gain * sample->volume) >> 14;
    left = (sound->left * gain) >> 14;
    right = (sound->right * gain) >> 14;
    if (smooth) {
        int oldLeft = sound->channels[channel].volume.channel.left;
        int oldRight = sound->channels[channel].volume.channel.right;

        if (left > oldLeft + 0x1000)
            left = oldLeft + 0x1000;
        else if (left < oldLeft - 0x1000)
            left = oldLeft - 0x1000;
        if (right > oldRight + 0x1000)
            right = oldRight + 0x1000;
        else if (right < oldRight - 0x1000)
            right = oldRight - 0x1000;
    }
    sound->channels[channel].volume.channel.left = left;
    sound->channels[channel].volume.channel.right = right;
}

/* Selects RPM-appropriate engine samples and starts, updates, or stops their voices. */
void updateEngineSound(struct EngineSoundState *sound)
{
    int rpm;
    int i;
    struct EngineSoundSample *previous;
    struct EngineSoundSample *current;
    int first;

    rpm = sound->rpm;
    if (rpm < 200) {
        rpm = 200;
    }
    previous = 0;
    current = sound->samples;
    for (i = 0; i < (int)sound->sampleCount; i++, current++) {
        if (rpm >= current->low && rpm <= current->high) {
            sound->channels[0].sample = i;
            sound->channels[1].sample = -1;
            break;
        }
        if (previous != 0 && rpm > previous->high && rpm < current->low) {
            sound->channels[0].sample = i - 1;
            sound->channels[1].sample = i;
            break;
        }
        previous = current;
    }
    /* A sample that already plays stays on its channel. */
    first = sound->channels[0].sample;
    if (first == sound->channels[1].playing ||
        sound->channels[1].sample == sound->channels[0].playing) {
        sound->channels[0].sample = sound->channels[1].sample;
        sound->channels[1].sample = first;
    }
    for (i = 0; i < 2; i++) {
        if (sound->channels[i].sample == sound->channels[i].playing &&
            sound->channels[i].handle >= 0) {
            if (sound->channels[i].sample >= 0) {
                setEngineSoundPitch(sound, i, rpm, 1);
                setEngineSoundVolume(sound, i, rpm, 1);
                setVoicePitch(&sound->channels[i].handle, sound->channels[i].pitch);
                setVoiceVolume(&sound->channels[i].handle, &sound->channels[i].volume);
            }
        } else {
            if (sound->channels[i].handle >= 0) {
                stopSoundVoice(&sound->channels[i].handle);
                detachVoiceHandle(&sound->channels[i].handle);
            }
            if (sound->channels[i].sample >= 0) {
                struct SoundVoiceParams params;
                setEngineSoundPitch(sound, i, rpm, 0);
                setEngineSoundVolume(sound, i, rpm, 0);
                sound->channels[i].sampleAddress =
                    sound->samples[sound->channels[i].sample].address >> 3;
                params.volume = sound->channels[i].volume;
                params.pitch = sound->channels[i].pitch;
                params.sampleAddress = sound->channels[i].sampleAddress;
                params.envelope.word = 0x3000f;
                params.priority = sound->priority;
                params.length = 0;
                params.reverb = 1;
                playSoundVoice(&sound->channels[i].handle, &params);
            }
            sound->channels[i].playing = sound->channels[i].sample;
        }
    }
}

/* Binds an engine sound list to two cleared playback channels. */
void initializeEngineSound(struct EngineSoundState *sound, struct EngineSoundBank *bank,
                           int list, unsigned char priority)
{
    int i;

    sound->priority = priority;
    sound->sampleCount = bank->lists[list].count;
    sound->samples = bank->lists[list].samples;
    sound->pitchScale = 0x1000;
    sound->left = SOUND_VOLUME_MAX;
    sound->right = SOUND_VOLUME_MAX;
    sound->unused6 = SOUND_VOLUME_UNIT;
    for (i = 0; i < 2; i++) {
        sound->channels[i].handle = -1;
        sound->channels[i].sample = -1;
        sound->channels[i].playing = -1;
    }
}

/* Stops and detaches both engine sound channel voices. */
void stopEngineSound(struct EngineSoundState *sound)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (sound->channels[i].handle >= 0) {
            stopSoundVoice(&sound->channels[i].handle);
            detachVoiceHandle(&sound->channels[i].handle);
        }
    }
}

/* Stores an engine priority and propagates it to active channel voices. */
void setEngineSoundPriority(struct EngineSoundState *sound, unsigned char priority)
{
    int i;

    sound->priority = priority;
    for (i = 0; i < 2; i++) {
        if (sound->channels[i].handle >= 0)
            setVoicePriority(&sound->channels[i].handle, priority);
    }
}

/* Without a sample base, the samples stay where the bank says they are. */
/* Validates an engine bank and relocates its pointers and sample addresses. */
struct EngineSoundBank *relocateEngineBank(struct EngineSoundBank *bank, unsigned int sampleBase)
{
    unsigned int delta, j;
    int i;

    if (bank->header.magic != ENGINE_BANK_MAGIC)
        return 0;
    delta = (unsigned int)bank - bank->header.base;
    bank->header.base = (unsigned int)bank;
    bank->header.sampleData += delta;
    for (i = 0; i < 2; ++i) {
        if (bank->lists[i].samples)
            *(unsigned int *)&bank->lists[i].samples += delta;
    }

    if (sampleBase) {
        unsigned int sampleDelta = sampleBase - bank->header.sampleBase;
        bank->header.sampleBase = sampleBase;
        for (i = 0; i < 2; ++i) {
            struct EngineSoundSample *sample = bank->lists[i].samples;
            for (j = 0; j < bank->lists[i].count; ++j, ++sample)
                sample->address += sampleDelta;
        }
    }
    return bank;
}

/* Initializes the SPU2 client, core defaults, transfer mode, and voice state. */
void initializeSoundDriver(void)
{
    if (g_soundInitialized)
        return;

    sceSpu2RemoteInit();
    sceSifInitIopHeap();

    /* Configure each SPU2 core's reverb boundary and startup command. */
    sceSpu2Remote(1, SPU2_SET_CORE, 0);
    g_soundCommonAttributes.mask = SPU2_COMMON_LEFT | SPU2_COMMON_RIGHT;
    g_soundCommonAttributes.left = SOUND_VOLUME_MAX;
    g_soundCommonAttributes.right = SOUND_VOLUME_MAX;
    sceSpu2Remote(1, SPU2_SET_COMMON, &g_soundCommonAttributes);
    sceSpu2Remote(1, SPU2_SET_REVERB_END, 0x1fffff);
    sceSpu2Remote(1, 10, 0, 0);

    sceSpu2Remote(1, SPU2_SET_CORE, 1);
    g_soundCommonAttributes.mask = SPU2_COMMON_LEFT | SPU2_COMMON_RIGHT;
    g_soundCommonAttributes.left = SOUND_VOLUME_MAX;
    g_soundCommonAttributes.right = SOUND_VOLUME_MAX;
    sceSpu2Remote(1, SPU2_SET_COMMON, &g_soundCommonAttributes);
    sceSpu2Remote(1, SPU2_SET_REVERB_END, 0x1dffff);
    sceSpu2Remote(1, 10, 0, 0);

    sceSpu2Remote(1, SPU2_SET_CORE, 0);
    sceSpu2Remote(1, SPU2_SET_TRANSFER_MODE, 0);
    memset(&g_soundVoiceState, 0, sizeof(g_soundVoiceState));
    g_soundVoiceState.lastVoice = SOUND_VOICE_COUNT - 1;
    setSoundUpdateRate(60);
    /* Send the SPU2 startup handshake with its DMA parameter buffer. */
    sceSpu2Remote(1, 0x100, 1, g_spu2StartupData);
    g_soundInitialized = 1;
}

/* Stores the sound update rate and derives its fixed-point tick step. */
void setSoundUpdateRate(int rate)
{
    g_soundVoiceState.rate = rate;
    g_soundVoiceState.step = (rate << 8) / 60;
}

/* Clears the sequencer state, slot handles, volume, and default update rate once. */
void initializeSequencer(void)
{
    struct SeqSlot *slot;
    int i;

    if (!g_sequencerInitialized) {
        memset(&g_sequencer, 0, sizeof(g_sequencer));
        g_sequencer.first = 0;
        g_sequencer.volume = SOUND_VOLUME_MAX;
        g_sequencer.lastSlot = 0;
        for (i = 0, slot = g_sequencer.slots; i < SEQ_SLOT_COUNT; ++i, ++slot)
            slot->handle = -1;
        setSequencerRate(60);
        g_sequencerInitialized = 1;
    }
}

/* Sets the rate used to convert sequence tempo into update ticks. */
void setSequencerRate(int rate)
{
    g_sequencer.rate = rate;
}

/* Allocates a voice, binds its optional handle, and starts the requested sound. */
void playSoundVoice(signed char *handle, const struct SoundVoiceParams *params)
{
    int index = allocateSoundVoice(params->priority);

    if (handle)
        *handle = index;
    if (index >= 0) {
        g_soundVoiceState.voices[index].state = VOICE_IN_USE;
        g_soundVoiceState.voices[index].handle = handle;
        startSoundVoice(index, params);
    }
}

/* Validates a sequence bank and relocates every track pointer. */
struct SeqBank *relocateSequenceBank(struct SeqBank *bank)
{
    unsigned int delta, i;
    int j;

    if (bank->magic != SEQUENCE_BANK_MAGIC)
        return 0;
    delta = (unsigned int)bank - bank->base;
    bank->base = (unsigned int)bank;
    for (i = 0; i < bank->count; ++i) {
        for (j = 0; j < SEQ_TRACK_COUNT; ++j) {
            if (bank->sequences[i].tracks[j])
                *(unsigned int *)&bank->sequences[i].tracks[j] += delta;
        }
    }
    return bank;
}

/* Adds a sequence to the head of the active playback list. */
void linkSequence(struct Sequence *sequence)
{
    struct Sequence *first = g_sequencer.first;
    g_sequencer.first = sequence;
    sequence->next = first;
}

/* Recomputes sequence and per-track volumes from the global sequencer volume. */
void updateSequenceVolumes(struct Sequence *sequence)
{
    struct SeqTrack *track;
    int i, volume;

    volume = (g_sequencer.volume * sequence->volume) >> 14;
    sequence->currentVolume = volume;
    for (i = 0, track = sequence->tracks; i < SEQ_TRACK_COUNT; ++i, ++track)
        track->currentVolume = (volume * (unsigned int)track->volume) >> 14;
}

/* Moves a sequence to the active list after refreshing its track volumes. */
void playSequence(struct Sequence *sequence)
{
    unlinkSequence(sequence);
    updateSequenceVolumes(sequence);
    linkSequence(sequence);
}

/* Enables or disables SPU2 reverb. */
void setReverbEnabled(int enabled)
{
    sceSpu2Remote(1, SPU2_SET_REVERB, enabled);
}

/* Sets the left and right SPU2 reverb levels. */
void setReverbVolume(int left, int right)
{
    struct Spu2ReverbAttributes reverb;

    reverb.mask = SPU2_REVERB_LEFT | SPU2_REVERB_RIGHT;
    reverb.left = left;
    reverb.right = right;
    sceSpu2Remote(1, SPU2_SET_REVERB_ATTRIBUTES, &reverb);
}

/* Echo and delay take a delay, and echo a feedback, after the mode. */
int setReverbMode(int mode, ...)
{
    struct Spu2ReverbAttributes reverb;
    int type = mode & 255;
    int *arg;

    reverb.mask = SPU2_REVERB_MODE;
    reverb.mode = mode;
    /* Echo and delay modes consume delay; echo also consumes feedback. */
    arg = &type + 1;
    if (type == REVERB_ECHO || type == REVERB_DELAY) {
        ++arg;
        reverb.delay = arg[-1];
        reverb.mask |= SPU2_REVERB_DELAY;
    }
    if (type == REVERB_ECHO) {
        reverb.mask |= SPU2_REVERB_FEEDBACK;
        ++arg;
        reverb.feedback = arg[-1];
    }
    sceSpu2Remote(1, SPU2_SET_REVERB_ATTRIBUTES, &reverb);
    return 0;
}

/* Remove a sequence from the active playback list if it is present. */
void unlinkSequence(struct Sequence *sequence)
{
    struct Sequence *previous = 0;
    struct Sequence *current = g_sequencer.first;

    while (current) {
        if (current == sequence) {
            if (previous)
                previous->next = current->next;
            else
                g_sequencer.first = current->next;
            return;
        }
        previous = current;
        current = current->next;
    }
}

/* Initializes sequence timing, instruments, and all track cursors from a header. */
void openSequence(struct Sequence *sequence, struct SeqHeader *header,
                  struct SoundInstBank *instruments)
{
    int i;
    struct SeqTrack *track;

    unlinkSequence(sequence);
    sequence->next = 0;
    sequence->volume = header->volume;
    sequence->currentVolume = (g_sequencer.volume * header->volume) >> 14;
    sequence->instruments = instruments;
    /* 480 ticks a quarter note, and a tempo in millionths of a second. */
    sequence->time = sequence->step = 480000000 / g_sequencer.rate;
    sequence->tempo = header->tempo;
    for (i = 0; i < SEQ_TRACK_COUNT; ++i) {
        track = &sequence->tracks[i];
        track->next = header->tracks[i];
        SEQ_READ_VLQ(track->next, track->delay);
        track->volume = SOUND_VOLUME_UNIT;
        track->currentVolume = sequence->currentVolume;
        track->bend = 0;
        track->pan = 0;
        track->program = 0;
        track->loopDepth = -1;
    }
}

/* Sets the global sequencer volume and refreshes every active sequence. */
void setSequencerVolume(unsigned short volume)
{
    struct Sequence *sequence;

    g_sequencer.volume = volume;
    for (sequence = g_sequencer.first; sequence; sequence = sequence->next)
        updateSequenceVolumes(sequence);
}

/* Finds covering samples and allocates voices for one sequence note. */
void startSequenceNote(struct Sequence *sequence, struct SeqTrack *track, int note, int velocity,
                       int duration)
{
    struct SoundInstBank *instruments;
    struct SoundProgram *program;
    int programVolume;
    int noteVolume;
    int notePan;
    int i;
    struct SoundVoiceParams params;

    instruments = sequence->instruments;
    program = instruments->programs[track->program];
    programVolume = (int)(track->currentVolume * program->volume) >> 14;
    noteVolume = (int)(programVolume * g_soundVolumeCurve[velocity]) >> 14;
    notePan = track->pan + program->pan;
    for (i = 0; i < (int)program->sampleCount; i++) {
        struct SoundSample *sample = &instruments->samples[program->samples[i]];
        if (note >= (int)sample->minNote && note <= (int)sample->maxNote) {
            int index = g_sequencer.lastSlot;
            int tries = 0;
            struct SeqSlot *slot = &g_sequencer.slots[index];
            do {
                index++;
                slot++;
                if (index == SEQ_SLOT_COUNT) {
                    index = 0;
                    slot = g_sequencer.slots;
                }
                tries++;
                if (slot->handle < 0) {
                    int volume = (int)(noteVolume * sample->volume) >> 14;
                    int pitchNote = note << 8;
                    int pan = notePan + sample->pan - 128;
                    int bend = track->bend;
                    g_sequencer.lastSlot = index;
                    if (pan < 0) {
                        pan = 0;
                    } else if (pan >= 128) {
                        pan = 127;
                    }
                    slot->sequence = sequence;
                    slot->track = track;
                    slot->program = program;
                    slot->sample = sample;
                    slot->duration = duration + sequence->ticks;
                    slot->bend = bend;
                    slot->note = note;
                    slot->velocity = velocity;
                    slot->volume = track->currentVolume;
                    slot->pan = track->pan;
                    params.envelope = sample->envelope;
                    params.sampleAddress = sample->sampleAddress;
                    params.priority = sample->priority;
                    params.length = sample->length;
                    params.reverb = sample->reverb;
                    if (bend != 0) {
                        int range = (bend > 0) ? sample->bendUp : sample->bendDown;
                        pitchNote += (int)(bend * range) >> 5;
                    }
                    params.pitch = getNotePitch(pitchNote, sample->baseNote);
                    panSoundVolume(&params.volume, (volume * volume) >> 14, pan);
                    playSoundVoice(&slot->handle, &params);
                    break;
                }
            } while (tries < SEQ_SLOT_COUNT);
        }
    }
}

/* Consumes due track commands, schedules notes, and advances track loops and delays. */
void stepSequenceTracks(struct Sequence *sequence)
{
    int i;
    struct SeqTrack *track;

    for (i = 0, track = sequence->tracks; i < SEQ_TRACK_COUNT; i++, track++) {
        unsigned char *p = track->next;
        if (p == 0) {
            continue;
        }
        track->delay -= sequence->ticks;
        while (track->delay <= 0) {
            int command = *p++;
            if (command & SEQ_CMD_NOTE) {
                int velocity = *p++;
                int duration;
                command &= SEQ_CMD_NOTE_MASK;
                SEQ_READ_VLQ(p, duration);
                startSequenceNote(sequence, track, command, velocity,
                                  duration + sequence->ticks + track->delay);
            } else if (command & SEQ_CMD_PITCH) {
                track->bend = (((command & SEQ_CMD_PITCH_MASK) << 8) | *p++) - 8192;
            } else if (command & SEQ_CMD_SHORT_LOOP) {
                int depth = track->loopDepth + 1;
                track->loopCount[depth] = (command & SEQ_CMD_SHORT_LOOP_MASK) + 1;
                track->loopStart[depth] = p;
                track->loopDepth = depth;
            } else {
                switch (command) {
                case SEQ_OP_END:
                    p = 0;
                    goto trackDone;
                case SEQ_OP_LOOP_BEGIN:
                    command = track->loopDepth + 1;
                    track->loopCount[command] = *p++;
                    track->loopStart[command] = p;
                    track->loopDepth = command;
                    break;
                case SEQ_OP_LOOP_END:
                    if (track->loopCount[track->loopDepth] != 0) {
                        if (track->loopCount[track->loopDepth] != SEQ_LOOP_INFINITE) {
                            track->loopCount[track->loopDepth] =
                                track->loopCount[track->loopDepth] - 1;
                        }
                        p = track->loopStart[track->loopDepth];
                    } else {
                        track->loopDepth--;
                    }
                    break;
                case SEQ_OP_PROGRAM:
                    track->program = *p++;
                    break;
                case SEQ_OP_VOLUME:
                    track->volume = g_soundVolumeCurve[*p++];
                    track->currentVolume = (sequence->currentVolume * track->volume) >> 14;
                    break;
                case SEQ_OP_PAN:
                    track->pan = *p++;
                    break;
                case SEQ_OP_TEMPO:
                    sequence->tempo = (p[0] << 16) | (p[1] << 8) | p[2];
                    p += 3;
                    break;
                }
            }
            SEQ_READ_VLQ(p, command);
            track->delay += command;
        }
    trackDone:
        track->next = p;
    }
}

/* Advances active sequences and fades, then updates their voices once per frame. */
void updateSequencer(void)
{
    struct Sequence *sequence;

    if (!g_soundInitialized || !g_sequencerInitialized)
        return;

    for (sequence = g_sequencer.first; sequence; sequence = sequence->next) {
        sequence->ticks = 0;
        while (sequence->time > 0) {
            sequence->ticks++;
            sequence->time -= sequence->tempo;
        }
        sequence->time += sequence->step;
        stepSequenceTracks(sequence);
        if (sequence->fade.count) {
            sequence->volume += stepVolumeFade(&sequence->fade);
            updateSequenceVolumes(sequence);
        }
    }

    if (g_sequencer.fade.count) {
        g_sequencer.volume += stepVolumeFade(&g_sequencer.fade);
        for (sequence = g_sequencer.first; sequence; sequence = sequence->next)
            updateSequenceVolumes(sequence);
    }
    updateSequenceVoices();
}

/* Expires active notes and propagates pitch, volume, and pan changes to voices. */
void updateSequenceVoices(void)
{
    struct SeqSlot *slot = g_sequencer.slots;
    int i;
    for (i = SEQ_SLOT_COUNT - 1; i >= 0; --i, ++slot) {
        if (slot->handle < 0)
            continue;
        if (!slot->sequence) {
            stopSoundVoice(&slot->handle);
            detachVoiceHandle(&slot->handle);
            continue;
        }
        if (slot->duration > 0) {
            slot->duration -= slot->sequence->ticks;
            if (slot->duration <= 0)
                stopSoundVoice(&slot->handle);
        }
        if (slot->track->bend != slot->bend) {
            struct SoundSample *sample = slot->sample;
            int range = slot->track->bend > 0 ? sample->bendUp : sample->bendDown;
            int note = (slot->note << 8) + ((range * slot->track->bend) >> 5);
            setVoicePitch(&slot->handle, getNotePitch(note, sample->baseNote));
            slot->bend = slot->track->bend;
        }
        if (slot->track->currentVolume != slot->volume || slot->track->pan != slot->pan) {
            union SoundVolume stereo;
            int programVolume = (slot->track->currentVolume * slot->program->volume) >> 14;
            int pan;
            int noteVolume = (programVolume * g_soundVolumeCurve[slot->velocity]) >> 14;
            int volume = (noteVolume * slot->sample->volume) >> 14;
            pan = slot->sample->pan + slot->track->pan + slot->program->pan;
            pan -= 128;
            if (pan < 0)
                pan = 0;
            else if (pan >= 128)
                pan = 127;
            panSoundVolume(&stereo, (volume * volume) >> 14, pan);
            setVoiceVolume(&slot->handle, &stereo);
            slot->volume = slot->track->currentVolume;
            slot->pan = slot->track->pan;
        }
    }
}

struct SoundVoiceState g_soundVoiceState __attribute__((aligned(8))) = { 0 };
struct SeqState g_sequencer = { 0 };

#include "sound_sine_table.inc"
