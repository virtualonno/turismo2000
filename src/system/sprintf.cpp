#include <stdarg.h>
#include "print_format.h"

extern "C" int sprintf(char *buffer, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int result = vsprintf(buffer, format, args);
    va_end(args);
    return result;
}
