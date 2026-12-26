#ifndef PRINT_FORMAT_H
#define PRINT_FORMAT_H

#include "vtable.h"

namespace pdistd {
/* Receives the characters formatToTarget produces, one at a time. */
class PrintFormatTargetBase {
public:
    virtual ~PrintFormatTargetBase();
    /* Returning -1 stops the formatter. */
    virtual int put(int character);
};

/* Returns the number of characters, or -1 if the target stopped it. */
extern "C" int formatToTarget(PrintFormatTargetBase *target, const char *format, void *arguments);

}

/* The class's constructor, destructor and type function as the compiler writes them: what they
   are given is the address of the object's virtual table pointer. */
extern "C" const struct VtableEntry **constructPrintFormatTargetBase(
    const struct VtableEntry **target);
extern "C" void destroyPrintFormatTargetBase(const struct VtableEntry **target, int flags);
extern "C" int *getPrintFormatTargetBaseTypeInfo();
extern int gPrintFormatTargetBaseTypeInfo[2];

/* Unlike the C library's, this doesn't end the string with a NUL. */
extern "C" int vsprintf(char *buffer, const char *format, void *arguments);

#endif
