/* The virtual table and the type name of pdistd::PrintFormatTargetBase, whose functions are
 * in src/boot/print_format.cpp.
 * Section: .rodata (0x002AFAE0..0x002AFB19, 57 bytes)
 */
#include "vtable.h"

extern char getPrintFormatTargetBaseTypeInfo[];
extern char destroyPrintFormatTargetBase[];
extern char discardCharacter[];

const struct VtableEntry kPrintFormatTargetBaseVtable[3] = {
    VTABLE_ENTRY(getPrintFormatTargetBaseTypeInfo),
    VTABLE_ENTRY(destroyPrintFormatTargetBase),
    VTABLE_ENTRY(discardCharacter)
};

const char kPrintFormatTargetBaseTypeName[] = "Q26pdistd21PrintFormatTargetBase";
