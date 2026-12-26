/* The empty exception frame table of a unit that holds only data, beside the allocator.
 * Section: .data (0x0029ED4C..0x0029ED4C, 0 bytes) */

__asm__(".globl g_allocatorDataFrames\ng_allocatorDataFrames = __FRAME_BEGIN__ + 0\n");
