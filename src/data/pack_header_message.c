/* Message of mpeg_stream.c about a pack header inside a packet of a program stream.
 * Section: .rodata (0x002B0010..0x002B0040, 48 bytes)
 */

const char kMsgMpegInvalidPackHeader[48] __attribute__((section(".rodata"), aligned(16))) =
    "pack_header_field_flag needs to be '0' in PS\n";
