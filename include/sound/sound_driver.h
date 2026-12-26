#ifndef SOUND_DRIVER_H
#define SOUND_DRIVER_H

/* 24-voice SPU2 sound driver, menu music sequencer, and RPM-blended engine audio.
 * Volumes scale against SOUND_VOLUME_UNIT; pitch 0x1000 plays at 44,100 Hz.
 * Notes are in semitones unless noted as 1/256-semitone units. */

#ifdef __cplusplus
extern "C" {
#endif

enum {
    SOUND_VOICE_COUNT = 24,
    SEQ_SLOT_COUNT = 25,
    SEQ_TRACK_COUNT = 16
};

enum {
    SOUND_VOLUME_UNIT = 0x4000,
    SOUND_VOLUME_MAX = 0x3fff       /* the highest that the sound chip takes */
};

/* The driver copies the pair as one word. */
union SoundVolume {
    struct {
        short left, right;
    } channel;
    unsigned int word;
};

/* The two envelope registers of a voice. */
union SoundEnvelope {
    unsigned int word;
    struct {
        unsigned short low, high;
    } half;
};


/* What a new voice plays. */
struct SoundVoiceParams {
    union SoundVolume volume;
    unsigned short pitch;
    unsigned int sampleAddress;     /* in sound memory, in units of 8 bytes */
    union SoundEnvelope envelope;
    unsigned short length;          /* in 960ths of a second at pitch 0x1000; 0 has no limit */
    unsigned char priority;         /* 0 is the most important */
    unsigned char reverb;
};

enum {
    VOICE_FREE = 0,
    VOICE_IN_USE = 1
};

enum {
    VOICE_UNLOCKED = 0,
    VOICE_LOCKED = 1,
    VOICE_CHANGING = 2              /* updateSoundVoices passes over the voice */
};

enum {
    VOICE_CHANGED_PITCH = 1,
    VOICE_CHANGED_VOLUME = 2,
    VOICE_CHANGED_SAMPLE = 4
};

/* sound_voice.S works on this layout too. */
struct SoundVoice {
    unsigned char state;
    unsigned char playing, keyed;
    unsigned char priority;
    unsigned char lock;
    unsigned char changed;
    unsigned char start, stop;
    union SoundVolume volume;
    unsigned short pitch;
    unsigned int sampleAddress;
    union SoundEnvelope envelope;
    signed char *handle;            /* set to -1 when the voice is taken away */
    unsigned int age;
    unsigned int length, position;
    unsigned char reverb;
};

struct SoundVoiceState {
    unsigned char lastVoice;        /* the search for a free voice starts behind it */
    unsigned char unused1;
    unsigned char updateReverb;
    unsigned short rate;            /* updates a second */
    unsigned short step;            /* 256 at 60 updates a second */
    struct SoundVoice voices[SOUND_VOICE_COUNT];
};

struct Spu2CommonAttributes;

extern struct SoundVoiceState g_soundVoiceState;
extern short g_soundSineTable[5120];            /* 4096 steps a turn, 0x1000 = 1.0 */
extern const unsigned short g_soundVolumeCurve[];
extern const unsigned short g_soundPanTable[];
extern struct Spu2CommonAttributes g_soundCommonAttributes;
extern int g_soundInitialized;
extern unsigned int g_soundUpdateCount;

void initializeSoundDriver(void);
void setSoundUpdateRate(int rate);

/* A handle holds the index of a voice, or -1. The driver keeps its address, so that
   it can take the voice away. Without a handle, a voice plays to its end. */
void playSoundVoice(signed char *handle, const struct SoundVoiceParams *params);
void stopSoundVoice(signed char *handle);
void detachVoiceHandle(signed char *handle);
void setVoicePitch(signed char *handle, unsigned short pitch);
void setVoicePriority(signed char *handle, unsigned char priority);
void setVoiceVolume(signed char *handle, const union SoundVolume *volume);

int allocateSoundVoice(int priority);
void startSoundVoice(int index, const struct SoundVoiceParams *params);
void updateSoundVoices(void);
void updateVoicesIfEnabled(void);

/* pan is 0 to 127, both notes are in 256ths of a semitone. */
void panSoundVolume(union SoundVolume *volume, int level, int pan);
unsigned short getNotePitch(int note, int baseNote);

enum {
    REVERB_STUDIO_C = 4,
    REVERB_ECHO = 7,
    REVERB_DELAY = 8
};

void setReverbEnabled(int enabled);
void setReverbVolume(int left, int right);
int setReverbMode(int mode, ...);


#define INSTRUMENT_BANK_MAGIC 0x54534e49    /* "INST" */
#define ENGINE_BANK_MAGIC 0x4e474e45        /* "ENGN" */
#define SEQUENCE_BANK_MAGIC 0x47514553      /* "SEQG" */

/* Both kinds of sample bank start with this. The file holds pointers relative to
   base; its samples follow the header and move to sound memory. */
struct SoundBankHeader {
    unsigned int magic, base;
    unsigned int headerSize;
    unsigned int sampleBase, sampleSize;
    unsigned char *sampleData;
};

struct SoundSample {
    unsigned int sampleAddress;
    unsigned short unused4;
    short volume;
    unsigned short baseNote;        /* the note of pitch 0x1000, in 256ths of a semitone */
    unsigned short length;
    unsigned char priority, pan, reverb, unused15;
    unsigned char minNote, maxNote;     /* MIDI note range mapped to this waveform */
    unsigned char bendDown, bendUp;     /* semitones at full pitch bend */
    union SoundEnvelope envelope;
};

struct SoundProgram {
    unsigned char sampleCount, pan;
    short volume;
    unsigned char samples[1];
};

struct SoundInstBank {
    struct SoundBankHeader header;
    unsigned int sampleCount;
    struct SoundSample *samples;
    unsigned int programCount;
    struct SoundProgram **programs;
};

/* A sample plays alone from low to high. Between two samples both play, and the
   volume passes from one to the other. */
struct EngineSoundSample {
    short divisor;                  /* pitch = multiplier * rpm / divisor */
    short low, high, volume;
    unsigned int multiplier;
    unsigned int address;           /* in bytes */
};

struct EngineSoundBank {
    struct SoundBankHeader header;
    struct {
        unsigned int count;
        struct EngineSoundSample *samples;
    } lists[2];
};

struct SoundInstBank *relocateInstrumentBank(struct SoundInstBank *bank, unsigned int sampleBase);
struct EngineSoundBank *relocateEngineBank(struct EngineSoundBank *bank, unsigned int sampleBase);
void uploadSoundSamples(unsigned int address, const unsigned char *data, unsigned int size);

struct CarEngineSoundPaths {
    char engine[16];
    char exhaust[24];
};

struct EngineSoundPaths {
    struct CarEngineSoundPaths cars[6];
};

extern const struct EngineSoundPaths kEngineSoundPaths;

struct SoundBankState {
    struct SoundBankHeader *header;
    unsigned int memorySize;        /* room for the header, never read */
    unsigned int sampleAddress;
};

void setSoundBankMemory(unsigned int start, unsigned int size);
void loadSoundBank(struct SoundBankState *bank, const char *path, int isEngineBank);
struct SoundSample *getSoundSample(struct SoundBankState *bank, int index);
void playSoundEffect(struct SoundBankState *bank, int index, int pan, int volume, int priority);

/* Persistent looping effect voice; negative priority uses the waveform's own priority. */
struct SoundEffectVoice {
    struct SoundSample *sample;
    signed char handle;
};

void initializeEffectVoice(struct SoundEffectVoice *voice, struct SoundSample *sample);
void updateEffectVoice(struct SoundEffectVoice *voice, int left, int right, int priority,
                       int pitchScale);
void stopEffectVoice(struct SoundEffectVoice *voice);


struct EngineSoundChannel {
    signed char handle;
    signed char sample, playing;    /* requested and active waveform index, or -1 */
    union SoundVolume volume;
    unsigned short pitch;
    unsigned int sampleAddress;
};

struct EngineSoundState {
    struct EngineSoundSample *samples;
    unsigned char sampleCount;
    unsigned char priority;
    short unused6;                  /* set to SOUND_VOLUME_UNIT, never read */
    unsigned short rpm;
    short pitchScale;
    short left, right;
    struct EngineSoundChannel channels[2];
};

void initializeEngineSound(struct EngineSoundState *sound, struct EngineSoundBank *bank,
                           int list, unsigned char priority);
void setEngineSoundPriority(struct EngineSoundState *sound, unsigned char priority);
void updateEngineSound(struct EngineSoundState *sound);
void stopEngineSound(struct EngineSoundState *sound);


struct SeqHeader {
    unsigned short volume;
    int tempo;                      /* microseconds a quarter note */
    unsigned char *tracks[SEQ_TRACK_COUNT];
};

struct SeqBank {
    unsigned int magic, base, count;
    struct SeqHeader sequences[1];
};

struct SeqTrack {
    unsigned char *next;            /* 0 once the track has ended */
    int delay;                      /* ticks to the command at next */
    unsigned short volume, currentVolume;
    short bend;                     /* -8192 to 8191 */
    short unused14;
    unsigned char pan, program;
    signed char loopDepth;
    unsigned char *loopStart[4];
    unsigned char loopCount[4];
};

/* A volume change in steps, one for each update of the sequencer. */
struct SeqFadeState {
    unsigned short count;
    short step, direction;
    short remainder, total, error;
};

struct Sequence {
    struct Sequence *next;
    unsigned short volume, currentVolume;
    int tempo;
    int time, step;                 /* time gains step and loses tempo a tick */
    unsigned int ticks;             /* of this update */
    struct SoundInstBank *instruments;
    struct SeqFadeState fade;
    struct SeqTrack tracks[SEQ_TRACK_COUNT];
};

/* Active sequencer voice allocation. */
struct SeqSlot {
    struct Sequence *sequence;
    struct SeqTrack *track;
    struct SoundProgram *program;
    struct SoundSample *sample;
    int duration;
    unsigned short volume;
    short bend;
    unsigned char note, velocity, pan;
    signed char handle;
};

struct SeqState {
    void *first;                /* struct Sequence; its type differs from that of the links */
    unsigned short rate, volume;
    unsigned char lastSlot, unused9[3];
    struct SeqFadeState fade;
    struct SeqSlot slots[SEQ_SLOT_COUNT];
};

extern struct SeqState g_sequencer;
extern int g_sequencerInitialized;

void initializeSequencer(void);
void setSequencerRate(int rate);
void setSequencerVolume(unsigned short volume);
void updateSequencer(void);
struct SeqBank *relocateSequenceBank(struct SeqBank *bank);
void openSequence(struct Sequence *sequence, struct SeqHeader *header,
                  struct SoundInstBank *instruments);
void playSequence(struct Sequence *sequence);
void stopSequence(struct Sequence *sequence);
void unlinkSequence(struct Sequence *sequence);

void startVolumeFade(struct SeqFadeState *fade, int from, int to, int milliseconds);
int stepVolumeFade(struct SeqFadeState *fade);
void fadeSequenceVolume(struct Sequence *sequence, unsigned short volume, int milliseconds);
void fadeSequencerVolume(unsigned short volume, int milliseconds);

#ifdef __cplusplus
}
#endif
#endif
