#ifndef GAME_SOUND_H
#define GAME_SOUND_H

/* What the game plays. The race music streams from the disc, the menu music comes
   from the sequencer. */

/* For playMenuSound. The menu plays only these of the 13 sounds in the table. */
enum MenuSound {
    MENU_SOUND_MOVE = 5,
    MENU_SOUND_BLOCKED = 6,
    MENU_SOUND_START = 7,
    MENU_SOUND_CONFIRM = 8,
    MENU_SOUND_CANCEL = 9,
    MENU_SOUND_SWITCH = 10
};

struct MenuSoundEffect {
    int bank;                           /* 0 for the effect bank, else the system bank */
    int leftSample, rightSample;        /* one sample for both sides plays in the middle */
};

#ifdef __cplusplus
extern "C" {
#endif

void initializeSound(void);
void playRaceMusic(int index);
void stopRaceMusic(void);
void playMenuMusic(int index);
void stopMenuMusic(void);
void playMenuSound(int index);

#ifdef __cplusplus
}
#endif

#endif
