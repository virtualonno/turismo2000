/* Three of the names that scePadStateIntToStr and scePadReqIntToStr return. The shorter
 * ones are small data.
 * Section: .rodata (0x002AFC48..0x002AFC78, 48 bytes)
 */

struct PadMessages {
    char findCtpOne[16];
    char disconnect[16];
    char requestComplete[16];
};

const struct PadMessages g_padMessages __attribute__((section(".rodata"), aligned(8))) = {
    "FINDCTP1",
    "DISCONNECT",
    "COMPLETE"
};

__asm__(".globl kPadStateFindCtpOne\nkPadStateFindCtpOne = g_padMessages + 0\n");
__asm__(".globl kPadStateDisconnect\nkPadStateDisconnect = g_padMessages + 16\n");
__asm__(".globl kPadRequestComplete\nkPadRequestComplete = g_padMessages + 32\n");
