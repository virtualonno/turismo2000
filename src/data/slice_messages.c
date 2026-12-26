/* Messages of mpeg_motion.c about a slice.
 * Section: .rodata (0x002B0340..0x002B0398, 88 bytes)
 */

struct MpegSliceMessages {
    char codeRange[56];
    char error[32];
};

const struct MpegSliceMessages g_mpegSliceMessages
    __attribute__((section(".rodata"), aligned(16))) = {
    "code < SLICE_START_CODE_A || code > SLICE_START_CODE_B\n",
    "_sliceA0(): error happens\n"
};

__asm__(".globl kMsgMpegSliceCodeRange\nkMsgMpegSliceCodeRange = g_mpegSliceMessages + 0\n");
__asm__(".globl kMsgMpegSliceError\nkMsgMpegSliceError = g_mpegSliceMessages + 56\n");
