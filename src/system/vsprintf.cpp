#include "print_format.h"
#include "type_info.h"
#include "vtable.h"
#define __EMBEDDED_CXX__
#include <new>
#include <typeinfo>

/* In the original, PrintTarget is a class derived from PrintFormatTargetBase
   inside an unnamed namespace. The compiler makes up that namespace's name from
   the file name, the clock and the process number (`aUbw41`), and the class's
   type name repeats it, so compiling an unnamed namespace again can't reproduce
   the original string. What the compiler made of the class is written out here. */
extern "C" void _$_Q26pdistd21PrintFormatTargetBase(void *, int);
extern int __tiQ26pdistd21PrintFormatTargetBase[2];

struct PrintTarget;
extern "C" int *getPrintTargetTypeInfo(void);
void destroyPrintTarget(PrintTarget *target, int flags);

/* Stores the characters in the caller's buffer without checking its size. */
struct PrintTarget {
    pdistd::PrintFormatTargetBase base;
    char *cursor;

    static const struct VtableEntry kVtable[3];
    static const char kTypeName[];

    PrintTarget(char *buffer)
    {
        *(const struct VtableEntry **)&base = kVtable;
        cursor = buffer;
    }

    int put(int character);
};

int PrintTarget::put(int character)
{
    *cursor++ = character;
    return 0;
}

/* The HUD clears its buffers before it calls this. The MPEG library's error
   routines don't, so their messages end in whatever the stack held. */
extern "C" int vsprintf(char *buffer, const char *format, void *arguments)
{
    PrintTarget target(buffer);
    return pdistd::formatToTarget(&target.base, format, arguments);
}

/* The compiler also emits the constructor, type function and destructor as
   functions of their own. The virtual table holds the last two. */
PrintTarget *constructPrintTarget(PrintTarget *target, char *buffer)
{
    return new (target) PrintTarget(buffer);
}

int gPrintTargetTypeInfo[3];

extern "C" int *getPrintTargetTypeInfo(void)
{
    if (!gPrintTargetTypeInfo[0]) {
        (void)typeid(pdistd::PrintFormatTargetBase);
        __rtti_si(gPrintTargetTypeInfo, PrintTarget::kTypeName,
                  (const std::type_info *)__tiQ26pdistd21PrintFormatTargetBase);
    }
    return gPrintTargetTypeInfo;
}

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
