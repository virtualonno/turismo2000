/* Unchecked character-buffer formatter target and vsprintf entry point. */
#include "print_format.h"

namespace {

/* Writes formatted characters straight into a caller-supplied buffer. */
struct PrintTarget : pdistd::PrintFormatTargetBase {
    char *cursor;

    /* Initializes the target over the caller's output buffer. */
    PrintTarget(char *buffer) : cursor(buffer) {}
    virtual int put(int character);
};

/* Stores one character at the cursor and advances it without bounds checking. */
int PrintTarget::put(int character)
{
    *cursor++ = character;
    return 0;
}

}

/* Formats the argument list through PrintTarget without appending a NUL terminator. */
extern "C" int vsprintf(char *buffer, const char *format, void *arguments)
{
    PrintTarget target(buffer);
    return pdistd::formatToTarget(&target, format, arguments);
}
