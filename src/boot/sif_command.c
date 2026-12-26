#include "ee_scalar.h"
#include "ee_hw_regs.h"
#include "ee_kernel_calls.h"
#include <stdarg.h>
#include "sif_internal.h"

/* The kernel's own printf. It writes to the serial port or, for scePrintf, line by line to the
   debugging host. */

#define CONSOLE_LINE_SIZE 128
#define SIO_TX_FULL       0x8000

extern char gConsoleLine[CONSOLE_LINE_SIZE];
extern int gConsoleLineLength;

extern void kputs(const char *);

int kputchar(int ch)
{
    while (*EE_SIO_ISR & SIO_TX_FULL)
        ;
    *EE_SIO_TXFIFO = ch;
    return ch;
}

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

void serialPutchar(int ch)
{
    if (ch == '\n') {
        kputchar('\r');
        kputchar('\n');
    } else {
        kputchar(ch);
    }
}

/* The whole part of the double with these bits, without its sign. It is rounded up from three
   quarters on. */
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

/* The bits of the double with this value. Nothing calls it. */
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

/* Six digits after the point and an exponent of ten. The digits always come out as 0, because
   ftoi expects the bits of a double and gets the product as a whole number. */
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
                /* Optional zero-pad field width: one or two decimal digits, capped at 31. */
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
                /* Unsigned octal conversion built backward into buf[31]. */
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
                /* Lowercase unsigned hexadecimal conversion into buf[31]. */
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
                /* Signed decimal conversion; negative sign precedes zero padding. */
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
                /* Unsigned decimal conversion into buf[31]. */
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
                /* Single-precision float promoted to scientific notation via printfloat. */
                float f = va_arg(args, float);
                if (f == 0.0f)
                    gConsolePutChar('0');
                else
                    printfloat(f);
                break;
            }
            case 's': {
                /* Empty strings print "(null)" literally rather than checking str == 0. */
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

void kprintf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _printf(fmt, args);
    va_end(args);
}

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

void _set_sreg(void *data, void *arg)
{
    sceSifCmdSRData *cmd = data;
    struct SifCmdState *state = arg;
    state->sregs[cmd->rno] = cmd->value;
}

void _change_addr(void *data, void *arg)
{
    sceSifCmdCSData *cmd = data;
    struct SifCmdState *state = arg;
    state->iopBuffer = (sceSifCmdHdr *)cmd->newaddr;
}

unsigned int sceSifGetSreg(int index)
{
    return gSifSregs[index];
}
