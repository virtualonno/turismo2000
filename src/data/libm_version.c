/* How newlib's math functions report errors: 1 stands for the rules of X/Open.
 * Section: .rodata (0x002B09E8..0x002B09EC, 4 bytes)
 */

const int __fdlib_version __attribute__((section(".rodata"), aligned(4))) = 1;
