/* The virtual table of pdistd::Allocator.
 * Section: .rodata (0x002AE4D8..0x002AE4E8, 16 bytes)
 */
#include "vtable.h"

extern char __tfQ26pdistd9Allocator[];
extern char destroyAllocator[] __asm__("_$_Q26pdistd9Allocator");

const struct VtableEntry g_allocatorVtable[2]
    __attribute__((section(".rodata"), aligned(8))) = {
    VTABLE_ENTRY(__tfQ26pdistd9Allocator),
    VTABLE_ENTRY(destroyAllocator)
};

__asm__(".globl _vt$Q26pdistd9Allocator\n_vt$Q26pdistd9Allocator = g_allocatorVtable\n");
