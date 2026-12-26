#include "c_library.h"
#include "cd_stream.h"
#include "entry_sound.h"
#include "game_sound.h"
#include "volume.h"

extern SoundBankState g_systemSoundBank;
extern SoundBankState g_menuInstrumentBank;
extern const char *g_engineSoundPaths[][2];
extern SeqBank *g_menuSequenceBank;
extern Sequence g_menuSequence;
extern int g_menuMusicPlaying;
extern sceCdlFILE g_raceMusicFile[];

extern const MenuSoundEffect g_menuSoundEffects[];

extern "C" SeqBank *getMenuSequenceBank(void)
{
    return g_menuSequenceBank;
}

extern "C" SeqHeader *getMenuSequence(int index)
{
    SeqBank *bank = getMenuSequenceBank();
    return &bank->sequences[index];
}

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
extern "C" void playRaceMusic(int index)
{
    openCdStream(g_raceMusicFile[index].size - 38400, g_raceMusicFile[index].lsn);
    setCdStreamVolume(0, SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
    playCdStream(0);
}

extern "C" void stopRaceMusic(void)
{
    stopCdStream(0);
}

extern "C" void playMenuMusic(int index)
{
    stopMenuMusic();
    setSequencerVolume(SOUND_VOLUME_MAX);
    openSequence(&g_menuSequence, getMenuSequence(index),
                 (SoundInstBank *)g_menuInstrumentBank.header);
    playSequence(&g_menuSequence);
    g_menuMusicPlaying = 1;
}

extern "C" void stopMenuMusic(void)
{
    if (g_menuMusicPlaying) {
        stopSequence(&g_menuSequence);
        g_menuMusicPlaying = 0;
    }
}

extern "C" void playMenuSound(int index)
{
    const MenuSoundEffect *effect = &g_menuSoundEffects[index];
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
