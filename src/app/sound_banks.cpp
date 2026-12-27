/* Owns relocated menu, system, effect, engine, and streamed race-sound state. */
#include "c_library.h"
#include "cd_stream.h"
#include "entry_sound.h"
#include "game_sound.h"
#include "volume.h"

static SeqBank *g_menuSequenceBank;
static int g_menuMusicPlaying = 0;
static sceCdlFILE g_raceMusicFile[1];
static Sequence g_menuSequence;

/* Returns the relocated menu sequence bank. */
extern "C" SeqBank *getMenuSequenceBank(void)
{
    return g_menuSequenceBank;
}

extern "C" const struct EngineSoundPaths kEngineSoundPaths __attribute__((aligned(8))) = {
    {
        { "sound/21201.es", "sound/21201_n0.es" },
        { "sound/21506.es", "sound/21506_n0.es" },
        { "sound/21509.es", "sound/21509_n0.es" },
        { "sound/21706.es", "sound/21706_n0.es" },
        { "sound/21609.es", "sound/21609_n0.es" },
        { "sound/10021.es", "sound/10021_n0.es" }
    }
};

#define ENGINE_SOUND_PATHS(car) \
    { kEngineSoundPaths.cars[car].engine, kEngineSoundPaths.cars[car].exhaust }

extern "C" {
const char *g_engineSoundPaths[6][2] __attribute__((aligned(8))) = {
    ENGINE_SOUND_PATHS(0),
    ENGINE_SOUND_PATHS(1),
    ENGINE_SOUND_PATHS(2),
    ENGINE_SOUND_PATHS(3),
    ENGINE_SOUND_PATHS(4),
    ENGINE_SOUND_PATHS(5)
};
struct SoundBankState g_effectSoundBank __attribute__((section(".data"))) = { 0, 0, 0 };
struct SoundBankState g_systemSoundBank __attribute__((section(".data"), aligned(8))) = { 0, 0, 0 };
struct SoundBankState g_engineSoundBanks[6][2] __attribute__((section(".data"), aligned(8))) = {
    { { 0, 0, 0 } }
};
struct SoundBankState g_menuInstrumentBank __attribute__((section(".data"))) = { 0, 0, 0 };
}
#undef ENGINE_SOUND_PATHS

/* Returns the indexed sequence header from the menu sequence bank. */
extern "C" SeqHeader *getMenuSequence(int index)
{
    SeqBank *bank = getMenuSequenceBank();
    return &bank->sequences[index];
}

/* Initializes driver and sequencer rates, reverb, sound-bank memory, effect and engine banks, menu sequences, race CD streaming, and output volumes. */
/* Initializes driver and sequencer timing, reverb, bank memory, instrument banks, menu sequences, engine banks, race streaming, and output volumes. */
extern "C" void initializeSound()
{
    initializeSoundDriver();
    setSoundUpdateRate(60);
    initializeSequencer();
    setSequencerRate(60);
    setReverbMode(REVERB_STUDIO_C);
    setReverbEnabled(1);
    setReverbVolume(4095, 4095);
    setSoundBankMemory((unsigned int)malloc(0x8000), 0x8000);
    loadSoundBank(&g_effectSoundBank, "sound/se01.ins", 0);
    loadSoundBank(&g_systemSoundBank, "sound/sys.ins", 0);
    loadSoundBank(&g_menuInstrumentBank, "sound/menu.ins", 0);
    g_menuSequenceBank = (SeqBank *)loadVolumeFile("sound/menu.seq", 0, 0);
    relocateSequenceBank(getMenuSequenceBank());

    for (int i = 0; i < 6; ++i) {
        loadSoundBank(&g_engineSoundBanks[i][0], g_engineSoundPaths[i][0], 1);
        loadSoundBank(&g_engineSoundBanks[i][1], g_engineSoundPaths[i][1], 1);
    }
    while (!sceCdSearchFile(g_raceMusicFile, "\\RACE.PCM;1"))
        ;
    sceCdDiskReady(0);
    initializeCdStream(5);
    resetCdStream(0);
    setCdStreamBufferSize(0x80000);
    setCdStreamOutputVolume(0, SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
    setCdStreamOutputVolume(1, SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
    setCdStreamVolume(0, SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
}

/* There is one file, so index is always 0. */
/* Opens the indexed race PCM stream near its end offset, sets full output volume, and starts playback. */
extern "C" void playRaceMusic(int index)
{
    openCdStream(g_raceMusicFile[index].size - 38400, g_raceMusicFile[index].lsn);
    setCdStreamVolume(0, SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
    playCdStream(0);
}

/* Stops the race CD stream. */
extern "C" void stopRaceMusic(void)
{
    stopCdStream(0);
}

/* Stops prior menu music, opens the indexed sequence with the menu instrument bank, starts it, and marks it active. */
extern "C" void playMenuMusic(int index)
{
    stopMenuMusic();
    setSequencerVolume(SOUND_VOLUME_MAX);
    openSequence(&g_menuSequence, getMenuSequence(index),
                 (SoundInstBank *)g_menuInstrumentBank.header);
    playSequence(&g_menuSequence);
    g_menuMusicPlaying = 1;
}

/* Stops the active menu sequence and clears its playing flag. */
extern "C" void stopMenuMusic(void)
{
    if (g_menuMusicPlaying) {
        stopSequence(&g_menuSequence);
        g_menuMusicPlaying = 0;
    }
}

/* Selects a table-mapped effect and bank, then plays one centered sample or separate left and right samples. */
extern "C" void playMenuSound(int index)
{
    static const MenuSoundEffect kMenuSoundEffects[13] = {
        { 0, 0, 1 }, { 0, 2, 3 }, { 0, 4, 4 }, { 0, 5, 5 }, { 1, 0, 0 },
        { 1, 1, 1 }, { 1, 2, 2 }, { 1, 3, 4 }, { 1, 5, 5 }, { 1, 6, 6 },
        { 1, 7, 7 }, { 1, 8, 9 }, { 1, 10, 10 }
    };
    const MenuSoundEffect *effect = &kMenuSoundEffects[index];
    int right = effect->rightSample;
    int left = effect->leftSample;
    SoundBankState *bank = effect->bank == 0 ? &g_effectSoundBank : &g_systemSoundBank;

    if (left == right) {
        playSoundEffect(bank, right, 64, SOUND_VOLUME_UNIT, 0);
    } else {
        playSoundEffect(bank, left, 0, SOUND_VOLUME_UNIT, 0);
        playSoundEffect(bank, right, 127, SOUND_VOLUME_UNIT, 0);
    }
}
