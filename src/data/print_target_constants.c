/* The virtual table and the type name of PrintTarget in src/boot/vsprintf.cpp.
 * Section: .rodata (0x002AFB20..0x002AFB6D, 77 bytes)
 */
#include "vtable.h"

extern char getPrintTargetTypeInfo[];
extern char destroyPrintTarget__FP11PrintTargeti[];
extern char put__11PrintTargeti[];

const struct VtableEntry kPrintTargetVtable[3] = {
    VTABLE_ENTRY(getPrintTargetTypeInfo),
    VTABLE_ENTRY(destroyPrintTarget__FP11PrintTargeti),
    VTABLE_ENTRY(put__11PrintTargeti)
};

const char kPrintTargetTypeName[] = "Q235_GLOBAL_$N$.._.._vsprintf.cxxaUbw4111PrintTarget";
