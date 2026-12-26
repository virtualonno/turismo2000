#include "c_library.h"
#include "sound_driver.h"
#include "volume.h"

static int g_soundVoiceUnused = 0;
static unsigned int g_nextSampleAddress = 0x5040;    /* the free part of sound memory starts here */
static unsigned int g_soundBankMemory = 0;
static unsigned int g_soundBankMemorySize = 0;

void playSoundSample(SoundSample *sample, int pan, int volume, int priority)
{
    SoundVoiceParams params;
    if (!volume)
        return;
    int level = volume * sample->volume >> 14;
    if (level > SOUND_VOLUME_MAX)
        level = SOUND_VOLUME_MAX;
    panSoundVolume(&params.volume, level, pan);
    params.pitch = getNotePitch(sample->minNote << 8, sample->baseNote);
    params.length = sample->length;
    params.envelope = sample->envelope;
    params.sampleAddress = sample->sampleAddress;
    if (priority < 0)
        params.priority = sample->priority;
    else
        params.priority = priority;
    params.reverb = sample->reverb;
    playSoundVoice(0, &params);
}

void initializeEffectVoice(SoundEffectVoice *voice, SoundSample *sample)
{
    voice->sample = sample;
    voice->handle = -1;
}

void updateEffectVoice(SoundEffectVoice *voice, int left, int right, int priority, int pitchScale)
{
    SoundVoiceParams params;
    if (!(left | right)) {
        stopEffectVoice(voice);
        return;
    }
    params.volume.channel.left = left < SOUND_VOLUME_UNIT ? left : SOUND_VOLUME_MAX;
    params.volume.channel.right = right < SOUND_VOLUME_UNIT ? right : SOUND_VOLUME_MAX;
    pitchScale =
        getNotePitch(voice->sample->minNote << 8, voice->sample->baseNote) * pitchScale >> 12;
    if (voice->handle >= 0) {
        if (priority >= 0)
            setVoicePriority(&voice->handle, priority);
        setVoicePitch(&voice->handle, pitchScale);
        setVoiceVolume(&voice->handle, &params.volume);
    } else {
        params.pitch = pitchScale;
        params.length = voice->sample->length;
        params.envelope = voice->sample->envelope;
        params.sampleAddress = voice->sample->sampleAddress;
        if (priority < 0)
            params.priority = voice->sample->priority;
        else
            params.priority = priority;
        params.reverb = voice->sample->reverb;
        playSoundVoice(&voice->handle, &params);
    }
}

void stopEffectVoice(SoundEffectVoice *voice)
{
    stopSoundVoice(&voice->handle);
    detachVoiceHandle(&voice->handle);
}

void initializeSoundBank(SoundBankState *bank, unsigned int start, unsigned int size)
{
    bank->header = (SoundBankHeader *)start;
    bank->memorySize = size;
    bank->sampleAddress = g_nextSampleAddress;
}

unsigned int setNextSampleAddress(unsigned int address);

/* Also gives back the samples of every bank loaded after this one. */
void releaseSoundBank(SoundBankState *bank)
{
    setNextSampleAddress(bank->sampleAddress);
}

/* Returns the size of the header, the part of the file that stays in main memory.
   The size of that memory isn't checked. */
unsigned int loadSoundBankFile(SoundBankState *bank, const char *path, int isEngineBank)
{
    unsigned char buffer[0x80000 + 64];
    SoundBankHeader *file = (SoundBankHeader *)(((int)buffer + 63) & ~63);
    unsigned int headerSize, sampleSize;

    loadVolumeFile(path, file, sizeof(buffer));
    if (!isEngineBank) {
        relocateInstrumentBank((SoundInstBank *)file, bank->sampleAddress);
        headerSize = file->headerSize;
        sampleSize = file->sampleSize;
        memcpy(bank->header, file, headerSize);
        relocateInstrumentBank((SoundInstBank *)bank->header, bank->sampleAddress);
        memcpy(file, file->sampleData, sampleSize);
        uploadSoundSamples(bank->header->sampleBase, (const unsigned char *)file, sampleSize);
    } else {
        relocateEngineBank((EngineSoundBank *)file, bank->sampleAddress);
        headerSize = file->headerSize;
        sampleSize = file->sampleSize;
        memcpy(bank->header, file, headerSize);
        relocateEngineBank((EngineSoundBank *)bank->header, bank->sampleAddress);
        memcpy(file, file->sampleData, sampleSize);
        uploadSoundSamples(bank->header->sampleBase, (const unsigned char *)file, sampleSize);
    }
    g_nextSampleAddress += (sampleSize + 63) & ~63;
    return headerSize;
}

void loadSoundBank(SoundBankState *bank, const char *path, int isEngineBank)
{
    unsigned int start = g_soundBankMemory;
    unsigned int remaining = g_soundBankMemorySize;
    initializeSoundBank(bank, start, remaining);
    unsigned int size = loadSoundBankFile(bank, path, isEngineBank);
    g_soundBankMemory = start + size;
    g_soundBankMemorySize = remaining - size;
}

SoundSample *getSoundSample(SoundBankState *bank, int index)
{
    return &((SoundInstBank *)bank->header)->samples[index];
}

void playSoundEffect(SoundBankState *bank, int index, int pan, int volume, int priority)
{
    playSoundSample(getSoundSample(bank, index), pan, volume, priority);
}

/* Returns the address used so far. */
unsigned int setNextSampleAddress(unsigned int address)
{
    unsigned int previous = g_nextSampleAddress;
    g_nextSampleAddress = address;
    return previous;
}

void setSoundBankMemory(unsigned int start, unsigned int size)
{
    g_soundBankMemory = start;
    g_soundBankMemorySize = size;
}
