#ifndef PGL_FORMAT_H
#define PGL_FORMAT_H

/* The formatter behind pgluPrintf. Each routine hands its characters to emit and
   returns how many it wrote, or -1. */

#include <stdarg.h>

enum {
    FORMAT_LEFT = 1,                /* '-' */
    FORMAT_PLUS = 2,                /* '+' */
    FORMAT_ZEROS = 4,               /* '0' */
    FORMAT_SPACE = 8,               /* ' ', without effect */
    FORMAT_ALTERNATE = 16           /* '#' */
};

/* Length modifiers parsed by __format_output ('h', 'l', 'L'). */
enum {
    FORMAT_LENGTH_DEFAULT = 0,
    FORMAT_LENGTH_SHORT = 1,
    FORMAT_LENGTH_LONG = 2,
    FORMAT_LENGTH_EXTENDED = 3
};

int __format_output(int (*emit)(int), const char *fmt, va_list args);
unsigned int __parseFormatNumber(const char **format);
int __formatString(int (*emit)(int), int flags, int width, int precision, const char *text);
int __formatDigits(int (*emit)(int), int flags, int width, int precision,
                   char signChar, const char *digits, int length, int base);
int __formatDecimal(int (*emit)(int), int flags, int width, int precision,
                    unsigned long value, int sign, int fixed);
int __formatOctal(int (*emit)(int), int flags, int width, int precision,
                  unsigned long value, char sign);
int __formatHex(int (*emit)(int), int flags, int width, int precision,
                unsigned long value, int format);

extern unsigned long gPowersOfTen[];   /* 10 to the 18th down to 1 */

#endif
