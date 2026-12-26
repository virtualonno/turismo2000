/* Small data of pgl_path.c, pgl_color.c and libpad.c.
 * Section: .sdata (0x002B2CC0..0x002B2CF0, 48 bytes)
 */

struct PglAndPadSmallData {
    char pglPathName[8];
    unsigned int pglRandomState;
    int padInitialized __attribute__((aligned(8)));
    char padStateError[8] __attribute__((aligned(8)));
    char padStateStable[8];
    char padStateExecCmd[8];
};

struct PglAndPadSmallData g_pglAndPadSmallData __attribute__((section(".sdata"), aligned(8))) = {
    "pglPath",
    0x32277070,
    0,
    "ERROR",
    "STABLE",
    "EXECCMD"
};

/* The empty name is the literal of libpad.c that follows. */
__asm__(".globl kPglPathName\nkPglPathName = g_pglAndPadSmallData + 0\n");
__asm__(".globl gPglRandomState\ngPglRandomState = g_pglAndPadSmallData + 8\n");
__asm__(".globl gPadInitialized\ngPadInitialized = g_pglAndPadSmallData + 16\n");
__asm__(".globl kPadStateError\nkPadStateError = g_pglAndPadSmallData + 24\n");
__asm__(".globl kPadStateStable\nkPadStateStable = g_pglAndPadSmallData + 32\n");
__asm__(".globl kPadStateExecCmd\nkPadStateExecCmd = g_pglAndPadSmallData + 40\n");
__asm__(".globl kPadStateNone\nkPadStateNone = g_pglAndPadSmallData + 48\n");
