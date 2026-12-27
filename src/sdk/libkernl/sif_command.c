/* Kernel console formatting and SIF/DECI2 command transport. */
#include "ee_scalar.h"
#include "ee_hw_regs.h"
#include "ee_kernel_calls.h"
#include <stdarg.h>
#include "sif_internal.h"

#define CONSOLE_LINE_SIZE 128
#define SIO_TX_FULL       0x8000

static char gConsoleLine[CONSOLE_LINE_SIZE] __attribute__((aligned(64)));
int gConsoleLineLength __attribute__((section(".data"))) = 0;
void (*gConsolePutChar)(int ch) = serialPutchar;

/* Write one character to the serial transmit FIFO. */
int kputchar(int ch)
{
    while (*EE_SIO_ISR & SIO_TX_FULL)
        ;
    *EE_SIO_TXFIFO = ch;
    return ch;
}

/* Buffer console characters into DECI2 lines and flush completed lines. */
void deci2Putchar(int ch)
{
    if (gConsoleLineLength >= CONSOLE_LINE_SIZE - 2) {
        gConsoleLine[CONSOLE_LINE_SIZE - 1] = 0;
        gConsoleLineLength = 0;
        kputs(gConsoleLine);
    }
    if (ch == '\n') {
        gConsoleLine[gConsoleLineLength++] = ch;
        gConsoleLine[gConsoleLineLength] = 0;
        gConsoleLineLength = 0;
        kputs(gConsoleLine);
    } else {
        gConsoleLine[gConsoleLineLength++] = ch;
    }
}

/* Write a character to serial output with CRLF translation. */
void serialPutchar(int ch)
{
    if (ch == '\n') {
        kputchar('\r');
        kputchar('\n');
    } else {
        kputchar(ch);
    }
}

/* Convert encoded double bits to the bounded decimal display value. */
int ftoi(unsigned long bits)
{
    long exponent = (long)((bits << 1) >> 53);
    exponent -= 1075;
    if (exponent < -53)
        return 0;
    if (exponent > 12)
        return 9999;
    bits = (bits << 12) >> 12;
    bits |= 1UL << 52;
    if (exponent < 0) {
        exponent = -exponent;
        /* Two more bits stay for the rounding. If only one bit goes, this shifts by 63. */
        bits >>= exponent - 2;
        if ((bits & 3) == 3)
            bits = (bits >> 2) + 1;
        else
            bits >>= 2;
    } else {
        bits <<= exponent;
    }
    return (int)bits;
}

/* Construct an encoded double value from a signed integer. */
double itof(ee_s64 value)
{
    ee_s64 exponent = 0;
    ee_u64 sign = 0;
    ee_s64 magnitude, biased;

    if (!value)
        return 0.0;
    magnitude = value;
    if (value < 0) {
        magnitude = -value;
        sign = 1UL << 63;
    }
    while (magnitude != 1) {
        magnitude >>= 1;
        ++exponent;
    }
    biased = exponent + 1023;
    if (exponent < 53) {
        value <<= 64 - exponent;
        value >>= 12;
    }
    return sign | (biased << 52) | value;
}

/* Console float formatter with six fractional digits and a decimal exponent. */
void printfloat(double value)
{
    int digits;
    int exponent = 0;

    if (value < 0.0) {
        value = 0.0 - value;
        gConsolePutChar('-');
    }
    if (value < 0.1) {
        while (value < 0.1) {
            value *= 10.0;
            --exponent;
        }
    } else if (value >= 1.0) {
        while (value >= 1.0) {
            value /= 10.0;
            ++exponent;
        }
    }
    digits = ftoi(value * 1000000.0);
    kprintf("0.%d", digits);
    if (exponent >= 0)
        kprintf("e+%d", exponent);
    else
        kprintf("e%d", exponent);
}

/* Format supported integer, string, character, and float conversions. */
void _printf(const char *fmt, va_list args)
{
    char buf[32], *p, *pad;
    long n;
    unsigned long u;
    int length;

    for (; *fmt; fmt++) {
        pad = 0;
        length = 0;
        if (*fmt == '%') {
        modifier:
            switch (*++fmt) {
            case '0': {
                            int first = fmt[1] - '0';
                int second = fmt[2];
                if ((unsigned char)first < 10) {
                    int width;
                    if ((unsigned int)(second - '0') < 10) {
                        width = first * 10 + (second - '0');
                        fmt += 2;
                        if (width > 31)
                            width = 31;
                    } else {
                        width = first;
                        fmt++;
                    }
                    pad = &buf[31 - width];
                    if (width > 0) {
                        char *fill = pad;

                        do {
                            *fill++ = '0';
                        } while (--width > 0);
                    }
                }
                goto modifier;
            }
            case 'l':
                length = 'l';
                goto modifier;
            case 'h':
                length = 'h';
                goto modifier;
            case 'o':
                if (length == 'l')
                    u = va_arg(args, unsigned long);
                else if (length == 'h')
                    u = va_arg(args, unsigned short);
                else
                    u = va_arg(args, unsigned int);
                p = buf + 31;
                *p = 0;
                if (!u)
                    *--p = '0';
                else {
                    while (u) {
                        *--p = (u & 7) + '0';
                        u >>= 3;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    gConsolePutChar(*p++);
                break;
            case 'x':
                if (length == 'l')
                    u = va_arg(args, unsigned long);
                else if (length == 'h')
                    u = va_arg(args, unsigned short);
                else
                    u = va_arg(args, unsigned int);
                p = buf + 31;
                *p = 0;
                if (!u)
                    *--p = '0';
                else {
                    while (u) {
                        unsigned long digit = u & 15;
                        if (digit < 10)
                            *--p = digit + '0';
                        else
                            *--p = digit + 'a' - 10;
                        u >>= 4;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    gConsolePutChar(*p++);
                break;
            case 'd':
                if (length == 'l')
                    n = va_arg(args, long);
                else if (length == 'h')
                    n = va_arg(args, short);
                else
                    n = va_arg(args, int);
                p = buf + 31;
                *p = 0;
                if (!n)
                    *--p = '0';
                else {
                    if (n < 0) {
                        n = -n;
                        gConsolePutChar('-');
                    }
                    while (n) {
                        *--p = n % 10 + '0';
                        n /= 10;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    gConsolePutChar(*p++);
                break;
            case 'u':
                if (length == 'l')
                    u = va_arg(args, unsigned long);
                else if (length == 'h')
                    u = va_arg(args, unsigned short);
                else
                    u = va_arg(args, unsigned int);
                p = buf + 31;
                *p = 0;
                if (!u)
                    *--p = '0';
                else {
                    while (u) {
                        *--p = u % 10 + '0';
                        u /= 10;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    gConsolePutChar(*p++);
                break;
            case 'e':
            case 'f': {
                float f = va_arg(args, float);
                if (f == 0.0f)
                    gConsolePutChar('0');
                else
                    printfloat(f);
                break;
            }
            case 's': {
                char *str = va_arg(args, char *);
                if (!*str) {
                    gConsolePutChar('(');
                    gConsolePutChar('n');
                    gConsolePutChar('u');
                    gConsolePutChar('l');
                    gConsolePutChar('l');
                    gConsolePutChar(')');
                } else {
                    p = str;
                    while (*p)
                        gConsolePutChar(*p++);
                }
                break;
            }
            case 'c':
                n = va_arg(args, char);
                gConsolePutChar(n);
                break;
            }
        } else
            gConsolePutChar(*fmt);
    }
}

/* Format arguments through the active kernel console character sink. */
void kprintf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _printf(fmt, args);
    va_end(args);
}

/* Format arguments through the line-buffered DECI2 console sink. */
void scePrintf(const char *fmt, ...)
{
    va_list args;
    void (*saved)(int) = gConsolePutChar;
    gConsolePutChar = deci2Putchar;
    va_start(args, fmt);
    _printf(fmt, args);
    va_end(args);
    gConsolePutChar = saved;
}
