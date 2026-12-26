/* Small data of the graphics library: whether pglInit has run, the state of libgraph and the
 * names of three DMA channels.
 * Section: .sdata (0x002B2C70..0x002B2CA8, 56 bytes)
 */

struct RendererSmallData {
    unsigned char pglInitialized;
    char pglInitName[8] __attribute__((aligned(8)));
    short graphInterlace, graphStandard, graphFrameMode, graphRevision;
    int graphVblankCallback, graphVblankHandler;
    char gifName[8];
    char vif1Name[8];
    char vif0Name[8];
};

struct RendererSmallData g_rendererSmallData __attribute__((section(".sdata"), aligned(8))) = {
    0,
    "pglInit",
    1, 2, 1, 3,                 /* interlaced, NTSC, a field per frame, revision 3 */
    0, 0,
    "GIF",
    "VIF1",
    "VIF0"
};

__asm__(".globl gPglInitialized\ngPglInitialized = g_rendererSmallData + 0\n");
__asm__(".globl kPglInitName\nkPglInitName = g_rendererSmallData + 8\n");
__asm__(".globl gGraphInterlace\ngGraphInterlace = g_rendererSmallData + 16\n");
__asm__(".globl gGraphStandard\ngGraphStandard = g_rendererSmallData + 18\n");
__asm__(".globl gGraphFrameMode\ngGraphFrameMode = g_rendererSmallData + 20\n");
__asm__(".globl gGraphRevision\ngGraphRevision = g_rendererSmallData + 22\n");
__asm__(".globl gGraphVblankCallback\ngGraphVblankCallback = g_rendererSmallData + 24\n");
__asm__(".globl gGraphVblankHandler\ngGraphVblankHandler = g_rendererSmallData + 28\n");
__asm__(".globl kGifName\nkGifName = g_rendererSmallData + 32\n");
__asm__(".globl kVif1Name\nkVif1Name = g_rendererSmallData + 40\n");
__asm__(".globl kVif0Name\nkVif0Name = g_rendererSmallData + 48\n");
