#include "print_format.h"
#include "type_info.h"
#define __EMBEDDED_CXX__
#include <new>

/* In the original, PrintTarget is a class derived from PrintFormatTargetBase
   inside an unnamed namespace. The compiler makes up that namespace's name from
   the file name, the clock and the process number, and the class's type name
   repeats it, so compiling the class again can't give the original's text. What
   the compiler made of the class is written out here instead. The virtual table
   and the type name are in src/data/print_target_constants.c. */
extern const struct VtableEntry kPrintTargetVtable[];
extern const char kPrintTargetTypeName[];
extern int gPrintTargetTypeInfo[3];

/* Stores the characters in the caller's buffer without checking its size. */
struct PrintTarget {
    const struct VtableEntry *vtable;
    char *cursor;

    PrintTarget(char *buffer)
    {
        constructPrintFormatTargetBase(&vtable);
        vtable = kPrintTargetVtable;
        cursor = buffer;
    }

    ~PrintTarget()
    {
        destroyPrintFormatTargetBase(&vtable, 2);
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
    return pdistd::formatToTarget((pdistd::PrintFormatTargetBase *)&target, format, arguments);
}

/* The compiler also emits the constructor, type function and destructor as
   functions of their own. The virtual table holds the last two. */
PrintTarget *constructPrintTarget(PrintTarget *target, char *buffer)
{
    return new (target) PrintTarget(buffer);
}

extern "C" int *getPrintTargetTypeInfo()
{
    if (!gPrintTargetTypeInfo[0]) {
        getPrintFormatTargetBaseTypeInfo();
        __rtti_si(gPrintTargetTypeInfo, kPrintTargetTypeName, (const std::type_info *)gPrintFormatTargetBaseTypeInfo);
    }
    return gPrintTargetTypeInfo;
}

void destroyPrintTarget(PrintTarget *target, int flags)
{
    destroyPrintFormatTargetBase(&target->vtable, flags);
}
