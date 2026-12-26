/* Heap serving menu object allocations: block list bounds, search state,
 * first-fit flag and vtable.
 * Section: .data (0x00266BC8..0x00266BE0, 24 bytes)
 */

char g_menuObjectHeap[24] __attribute__((aligned(4))) = { 0 };
