/* Unchecked character-buffer target and GNU v2 RTTI glue for the shared formatter. */
#include "print_format.h"
#include "type_info.h"
#include "vtable.h"
#define __EMBEDDED_CXX__
#include <new>
#include <typeinfo>

extern "C" void _$_Q26pdistd21PrintFormatTargetBase(void *, int);
extern int __tiQ26pdistd21PrintFormatTargetBase[2];

struct PrintTarget;
extern "C" int *getPrintTargetTypeInfo(void);
void destroyPrintTarget(PrintTarget *target, int flags);

struct PrintTarget {
    pdistd::PrintFormatTargetBase base;
    char *cursor;

    static const struct VtableEntry kVtable[3];
    static const char kTypeName[];

    /* Initializes the target vtable and output cursor over the caller's buffer. */
    PrintTarget(char *buffer)
    {
        *(const struct VtableEntry **)&base = kVtable;
        cursor = buffer;
    }

    int put(int character);
};

/* Stores one character at the cursor and advances it without bounds checking. */
int PrintTarget::put(int character)
{
    *cursor++ = character;
    return 0;
}

/* Formats the argument list through PrintTarget without appending a NUL terminator. */
extern "C" int vsprintf(char *buffer, const char *format, void *arguments)
{
    PrintTarget target(buffer);
    return pdistd::formatToTarget(&target.base, format, arguments);
}

/* Constructs a PrintTarget in caller-provided storage with placement new. */
PrintTarget *constructPrintTarget(PrintTarget *target, char *buffer)
{
    return new (target) PrintTarget(buffer);
}

int gPrintTargetTypeInfo[3];

/* Lazily initializes and returns PrintTarget's GNU v2 single-inheritance type_info storage. */
extern "C" int *getPrintTargetTypeInfo(void)
{
    if (!gPrintTargetTypeInfo[0]) {
        (void)typeid(pdistd::PrintFormatTargetBase);
        __rtti_si(gPrintTargetTypeInfo, PrintTarget::kTypeName,
                  (const std::type_info *)__tiQ26pdistd21PrintFormatTargetBase);
    }
    return gPrintTargetTypeInfo;
}

/* Forwards the supplied flags to PrintFormatTargetBase's compiler-emitted destructor path. */
void destroyPrintTarget(PrintTarget *target, int flags)
{
    _$_Q26pdistd21PrintFormatTargetBase(&target->base, flags);
}

extern char put__11PrintTargeti[];

const struct VtableEntry PrintTarget::kVtable[3] = {
    VTABLE_ENTRY(getPrintTargetTypeInfo),
    VTABLE_ENTRY(destroyPrintTarget),
    VTABLE_ENTRY(put__11PrintTargeti)
};

const char PrintTarget::kTypeName[] = "Q235_GLOBAL_$N$.._.._vsprintf.cxxaUbw4111PrintTarget";
