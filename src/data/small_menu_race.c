/* Small data of the units from main.cpp to course_loader.cpp: the frame thread, the menu's
 * objects and the race course.
 * Section: .sdata (0x002B2728..0x002B2940, 536 bytes)
 */
#include "vtable.h"

struct MenuAndRaceSmallData {
    char doneMessage[8];
    struct PaddedHeaderStrings bootHeaderStrings;
    struct HeaderStrings frameThreadHeaderStrings;
    struct GameObject *frameObject, *nextFrameObject;
    int frameThreadId, frameStopThreadId, framePauseThreadId;
    int menuMusicPlaying;
    struct HeaderStrings menuSequenceHeaderStrings __attribute__((aligned(8)));
    struct TaikenSequence *taikenSequence;
    struct HeaderStrings menuDrawableHeaderStrings;
    struct TexFile *menuTextureFile;
    struct Model *menuCarModel, *menuCarReflection;
    struct SelectColorUnit *whiteUnit, *silverUnit, *blackUnit, *redUnit, *yellowUnit;
    struct PaddedHeaderStrings menuWidgetHeaderStrings[15];
    struct RaceCourse *firstRaceCourse;
    char courseSceneFileName[8] __attribute__((aligned(8)));
};

struct MenuAndRaceSmallData g_menuAndRaceSmallData
    __attribute__((section(".sdata"), aligned(8))) = {
    "done.\n",
    PADDED_HEADER_STRINGS,
    HEADER_STRINGS,
    0, 0,
    -1, -1, -1,
    0,
    HEADER_STRINGS,
    0,
    HEADER_STRINGS,
    0,
    0, 0,
    0, 0, 0, 0, 0,
    {
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS
    },
    0,
    "seattle"
};

__asm__(".globl g_doneMessage\ng_doneMessage = g_menuAndRaceSmallData + 0\n");
__asm__(".globl g_frameObject\ng_frameObject = g_menuAndRaceSmallData + 52\n");
__asm__(".globl g_nextFrameObject\ng_nextFrameObject = g_menuAndRaceSmallData + 56\n");
__asm__(".globl g_frameThreadId\ng_frameThreadId = g_menuAndRaceSmallData + 60\n");
__asm__(".globl g_frameStopThreadId\ng_frameStopThreadId = g_menuAndRaceSmallData + 64\n");
__asm__(".globl g_framePauseThreadId\ng_framePauseThreadId = g_menuAndRaceSmallData + 68\n");
__asm__(".globl g_menuMusicPlaying\ng_menuMusicPlaying = g_menuAndRaceSmallData + 72\n");
__asm__(".globl g_taikenSequence\ng_taikenSequence = g_menuAndRaceSmallData + 100\n");
__asm__(".globl g_menuTextureFile\ng_menuTextureFile = g_menuAndRaceSmallData + 124\n");
__asm__(".globl g_menuCarModel\ng_menuCarModel = g_menuAndRaceSmallData + 128\n");
__asm__(".globl g_menuCarReflection\ng_menuCarReflection = g_menuAndRaceSmallData + 132\n");
__asm__(".globl g_menuWhiteUnit\ng_menuWhiteUnit = g_menuAndRaceSmallData + 136\n");
__asm__(".globl g_menuSilverUnit\ng_menuSilverUnit = g_menuAndRaceSmallData + 140\n");
__asm__(".globl g_menuBlackUnit\ng_menuBlackUnit = g_menuAndRaceSmallData + 144\n");
__asm__(".globl g_menuRedUnit\ng_menuRedUnit = g_menuAndRaceSmallData + 148\n");
__asm__(".globl g_menuYellowUnit\ng_menuYellowUnit = g_menuAndRaceSmallData + 152\n");
__asm__(".globl g_firstRaceCourse\ng_firstRaceCourse = g_menuAndRaceSmallData + 520\n");
__asm__(".globl g_courseSceneFileName\ng_courseSceneFileName = g_menuAndRaceSmallData + 528\n");
