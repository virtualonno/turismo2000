/* The reference that keeps __main in the program, and the header strings of a boot unit.
 * Section: .sdata (0x002B2700..0x002B2720, 32 bytes)
 */
#include "vtable.h"

extern char __main[];

struct BootSmallData {
    const void *mainReference;
    struct PaddedHeaderStrings headerStrings;
};

struct BootSmallData g_bootSmallData __attribute__((section(".sdata"), aligned(8))) = {
    __main,
    PADDED_HEADER_STRINGS
};
