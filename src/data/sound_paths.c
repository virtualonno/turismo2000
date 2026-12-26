/* Sound bank state records and engine audio path table.
 * Section: .data (0x00266988..0x00266A74, 236 bytes)
 */
#include "sound_driver.h"

#define ENGINE_SOUND_PATHS(car) \
    { kEngineSoundPaths.cars[car].engine, kEngineSoundPaths.cars[car].exhaust }

struct GameSoundBanks {
    const char *enginePaths[6][2];
    struct SoundBankState effects;
    unsigned int unused60;              /* aligns system to 8 B without padding size to 240 */
    struct SoundBankState system;
    unsigned int unused76;              /* aligns engines to 8 B without padding size to 240 */
    struct SoundBankState engines[6][2];
    struct SoundBankState menuInstruments;
};

struct GameSoundBanks g_gameSoundBanks __attribute__((section(".data"), aligned(8))) = {
    {
        ENGINE_SOUND_PATHS(0),
        ENGINE_SOUND_PATHS(1),
        ENGINE_SOUND_PATHS(2),
        ENGINE_SOUND_PATHS(3),
        ENGINE_SOUND_PATHS(4),
        ENGINE_SOUND_PATHS(5)
    }
};

__asm__(".globl g_engineSoundPaths\ng_engineSoundPaths = g_gameSoundBanks + 0\n");
__asm__(".globl g_effectSoundBank\ng_effectSoundBank = g_gameSoundBanks + 48\n");
__asm__(".globl g_systemSoundBank\ng_systemSoundBank = g_gameSoundBanks + 64\n");
__asm__(".globl g_engineSoundBanks\ng_engineSoundBanks = g_gameSoundBanks + 80\n");
__asm__(".globl g_menuInstrumentBank\ng_menuInstrumentBank = g_gameSoundBanks + 224\n");
