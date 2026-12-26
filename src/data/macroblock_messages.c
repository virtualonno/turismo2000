/* Message of mpeg_dma.c about a skipped macroblock in an intra picture.
 * Section: .rodata (0x002B0288..0x002B02A0, 24 bytes)
 */

const char kMsgMpegIntraSkip[24] __attribute__((section(".rodata"), aligned(8))) =
    "intra && skip MB\n";
