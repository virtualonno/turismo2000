/* The state of the C library: what newlib's _REENT_INIT gives its _impure_data, and
 * _impure_ptr, which points to it.
 * Section: .data (0x002A0CD0..0x002A0FC0, 752 bytes), .rodata (0x002B0FA0..0x002B0FA2, 2 bytes)
 */

static const char s_cLocale[2] __attribute__((section(".rodata"), aligned(8))) = "C";

struct NewlibState {
    struct ReentrancyData {
        int errorNumber;
        const void *standardInput, *standardOutput, *standardError;     /* files[0], [1] and [2] */
        int unused16[9];
        const char *currentLocale;
        int unused56[8];
        unsigned int nextRandom;
        int unused92[98];
        char files[3][88];
    } data;
    struct ReentrancyData *current;
};

extern struct NewlibState g_newlibState;

struct NewlibState g_newlibState __attribute__((section(".data"), aligned(8))) = {
    {
        0,
        g_newlibState.data.files[0], g_newlibState.data.files[1], g_newlibState.data.files[2],
        { 0 },
        s_cLocale,
        { 0 },
        1
    },
    &g_newlibState.data
};

__asm__(".globl _impure_ptr\n_impure_ptr = g_newlibState + 748\n");
