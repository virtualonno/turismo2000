/* C variadic entry point forwarding formatting to the shared buffer formatter. */
#include <stdarg.h>
#include "print_format.h"

/* Starts a va_list and forwards the destination, format, and arguments to vsprintf. */
extern "C" int sprintf(char *buffer, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int result = vsprintf(buffer, format, args);
    va_end(args);
    return result;
}
