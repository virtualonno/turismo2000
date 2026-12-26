/* Messages of movie_demux.c.
 * Section: .rodata (0x002AC348..0x002AC3A0, 88 bytes)
 */

struct MovieErrorMessages {
    char ptsBufferOverflow[24];
    char cannotAllocateIopMemory[32];
    char allocateIopMemoryFormat[32];
};

const struct MovieErrorMessages g_movieErrorMessages
    __attribute__((section(".rodata"), aligned(8))) = {
    "pts buffer overflow\n",
    "Cannot allocate IOP memory\n",
    "Allocate IOP memory 0x%08x\n"
};

__asm__(".globl kMsgPtsBufferOverflow\nkMsgPtsBufferOverflow = g_movieErrorMessages + 0\n");
__asm__(".globl kMsgCannotAllocIopMem\nkMsgCannotAllocIopMem = g_movieErrorMessages + 24\n");
__asm__(".globl kFmtAllocIopMem\nkFmtAllocIopMem = g_movieErrorMessages + 56\n");
