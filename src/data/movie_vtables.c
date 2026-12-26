/* Virtual tables of displayMpegPath3 and displayMpegPath2. The type name of their base stands
 * between them; the one of displayMpegPath2 is a literal of its own unit.
 * Section: .rodata (0x002AC130..0x002AC1E8, 184 bytes)
 */
#include "vtable.h"

extern char __tf16displayMpegPath3[];
extern char init__16displayMpegPath3iiiiiiii[];
extern char displayMpegPathThreeFini[] __asm__("fini__16displayMpegPath3");
extern char makeTag__16displayMpegPath3PvUiT1Uii[];
extern char displayMpegPathThreeGetPicture[] __asm__("getPicture__16displayMpegPath3");
extern char displayMpegPathThreeReleasePicture[] __asm__("releasePicture__16displayMpegPath3");
extern char start__16displayMpegPath3i[];
extern char displayMpegPathThreeStop[] __asm__("stop__16displayMpegPath3");
extern char clear__16displayMpegPath3Ui[];
extern char __tf16displayMpegPath2[];
extern char init__16displayMpegPath2iiiiiiii[];
extern char displayMpegPathTwoFini[] __asm__("fini__16displayMpegPath2");
extern char makeTag__16displayMpegPath2PvUiT1Uii[];
extern char displayMpegPathTwoGetPicture[] __asm__("getPicture__16displayMpegPath2");
extern char displayMpegPathTwoReleasePicture[] __asm__("releasePicture__16displayMpegPath2");
extern char start__16displayMpegPath2i[];
extern char displayMpegPathTwoStop[] __asm__("stop__16displayMpegPath2");
extern char clear__16displayMpegPath2Ui[];

struct DisplayMpegConstants {
    struct VtableEntry displayMpegPath3Vtable[9];
    char displayMpegPath3TypeName[24];
    char displayMpegTypeName[16];
    struct VtableEntry displayMpegPath2Vtable[9];
};

const struct DisplayMpegConstants g_displayMpegConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    {
        VTABLE_ENTRY(__tf16displayMpegPath3),
        VTABLE_ENTRY(init__16displayMpegPath3iiiiiiii),
        VTABLE_ENTRY(displayMpegPathThreeFini),
        VTABLE_ENTRY(makeTag__16displayMpegPath3PvUiT1Uii),
        VTABLE_ENTRY(displayMpegPathThreeGetPicture),
        VTABLE_ENTRY(displayMpegPathThreeReleasePicture),
        VTABLE_ENTRY(start__16displayMpegPath3i),
        VTABLE_ENTRY(displayMpegPathThreeStop),
        VTABLE_ENTRY(clear__16displayMpegPath3Ui)
    },
    "16displayMpegPath3",
    "11displayMpeg",
    {
        VTABLE_ENTRY(__tf16displayMpegPath2),
        VTABLE_ENTRY(init__16displayMpegPath2iiiiiiii),
        VTABLE_ENTRY(displayMpegPathTwoFini),
        VTABLE_ENTRY(makeTag__16displayMpegPath2PvUiT1Uii),
        VTABLE_ENTRY(displayMpegPathTwoGetPicture),
        VTABLE_ENTRY(displayMpegPathTwoReleasePicture),
        VTABLE_ENTRY(start__16displayMpegPath2i),
        VTABLE_ENTRY(displayMpegPathTwoStop),
        VTABLE_ENTRY(clear__16displayMpegPath2Ui)
    }
};

__asm__(".globl _vt$16displayMpegPath3\n_vt$16displayMpegPath3 = g_displayMpegConstants + 0\n");
__asm__(".globl g_displayMpegPath3TypeName\ng_displayMpegPath3TypeName = g_displayMpegConstants + 72\n");
__asm__(".globl g_displayMpegTypeName\ng_displayMpegTypeName = g_displayMpegConstants + 96\n");
__asm__(".globl _vt$16displayMpegPath2\n_vt$16displayMpegPath2 = g_displayMpegConstants + 112\n");
