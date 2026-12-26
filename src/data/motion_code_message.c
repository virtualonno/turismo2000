/* Message of mpeg_slice.c about a code that is not in the table of address increments.
 * Section: .rodata (0x002B0440..0x002B0478, 56 bytes)
 */

const char kFmtMpegBadAddressIncrement[56] __attribute__((section(".rodata"), aligned(16))) =
    "Invalid macroblock_address_increment code(0x%08x)";
