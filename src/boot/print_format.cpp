#include "print_format.h"
#include "type_info.h"

/* PrintFormatTargetBase's constructor, destructor, put and type function, written
   out as the functions the compiler makes of them. vsprintf.cpp writes out a
   class derived from this one and calls them by these names. The virtual table
   and the type name are in src/data/print_format_vtable.c. */
extern const struct VtableEntry kPrintFormatTargetBaseVtable[3];
extern const char kPrintFormatTargetBaseTypeName[];

extern "C" const struct VtableEntry **constructPrintFormatTargetBase(
    const struct VtableEntry **target)
{
    *target = kPrintFormatTargetBaseVtable;
    return target;
}

/* Bit 0 of flags asks for the memory to be freed too. */
extern "C" void destroyPrintFormatTargetBase(const struct VtableEntry **target, int flags)
{
    *target = kPrintFormatTargetBaseVtable;
    if (flags & 1)
        operator delete(target);
}

extern "C" int discardCharacter(pdistd::PrintFormatTargetBase *, int)
{
    return 0;
}

struct Parse {
    static int length(const char *text) {
        const char *end = text;
        while (*end)
            ++end;
        return end - text;
    }
    static int number(const char *s, const char **end) {
        int value = 0;
        int digit;
        while ((digit = (*s - '0') & 255) < 10) {
            ++s;
            value = value * 10 + digit;
        }
        *end = s;
        return value;
    }
};

extern const unsigned long kPowerOfTenBits[640];
extern const unsigned long kPowersOfTen[20];
extern const char kDigits[32];

template <class T>
static inline T nextFormatArg(char *&args)
{
    args += 8;
    T *slot = (T *)(args - 8);
    return *slot;
}

namespace pdistd {
/* Formats an argument list, giving each character to the target. */
extern "C" int formatToTarget(PrintFormatTargetBase *target, const char *format, void *arguments)
{
    char *args = (char *)arguments;
    enum { LEFT = 1, PLUS = 2, ZERO = 4, SPACE = 8, ALT = 16, GENERAL = 64 };
    enum { NORMAL, SHORT, LONG, LONG_LONG };
    enum { OCT, DEC, HEX };
    char buffer[634];
    int count = 0;
    int ch, next;
#define PUT(c) \
    { \
        if (target->put(c) == -1) \
            return -1; \
        ++count; \
    }
    for (;;) {
        ch = format[0];
        next = format[1];
        ++format;
        if (!ch)
            break;
        if (ch != '%') {
            PUT(ch);
            continue;
        }
        if (next == '%') {
            PUT('%');
            ++format;
            continue;
        }
        const char *start = format;
        int flags = 0, width = 0, precision = -1, size = NORMAL;
        for (; ; ++format) {
            ch = *format;
            switch (ch) {
            case '-':
                flags |= LEFT;
                continue;
            case '+':
                flags |= PLUS;
                continue;
            case '0':
                flags |= ZERO;
                continue;
            case ' ':
                flags |= SPACE;
                continue;
            case '#':
                flags |= ALT;
                continue;
            }
            if (ch >= '0' && ch <= '9') {
                width = Parse::number(format, &format);
                ch = *format;
            } else if (ch == '*') {
                width = nextFormatArg<int>(args);
                if (width < 0) {
                    width = -width;
                    flags |= PLUS;      /* the C library sets LEFT */
                }
                ch = *++format;
            }
            break;
        }
        if (ch == '.') {
            ch = *++format;
            if (ch >= '0' && ch <= '9')
                precision = Parse::number(format, &format);
            else if (ch == '*') {
                precision = nextFormatArg<int>(args);
                ++format;
            }
            if (precision < 0)
                precision = 0;
            ch = *format;
        }
        if (ch == 'L') {
            size = LONG_LONG;
            ch = *++format;
        } else if (ch == 'h') {
            size = SHORT;
            ch = *++format;
        } else if (ch == 'l') {
            size = LONG;
            ch = *++format;
            if (ch == 'l') {
                size = LONG_LONG;
                ch = *++format;
            }
        }
        ++format;
        int sign = 0, prefix = 0;       /* the lowest byte of prefix is its length */
        int fixed = 0;
        int radix, length, spaces, zeroes, exponent, tail, signLen, prefixLen;
        char *text;
        int expChar;
        long n;
        unsigned long value;
        int pad, total, digit;
        char *end, *p;
        switch (ch) {
        case 'c':
            PUT((char)nextFormatArg<int>(args));
            break;
        case 's': {
            text = nextFormatArg<char *>(args);
            end = text;
            length = Parse::length(end);
            if (precision >= 0 && length > precision)
                length = precision;
            spaces = 0;
            signLen = 0;
            prefixLen = 0;
            zeroes = 0;
            tail = 0;
            goto output;
        }
        case 'o':
            if (flags & ALT)
                prefix = ('0' << 8) | 1;
            radix = OCT;
            goto integer;
        case 'p':
            ch = 'x';
            size = NORMAL;
            flags |= ALT;
        case 'x': case 'X':
            if (flags & ALT)
                prefix = (ch << 16) | ('0' << 8) | 2;
            radix = HEX;
            goto integer;
        case 't':
            /* Insert a decimal point in the signed integer digits. */
            fixed = 1;
        case 'd': case 'i':
            sign = -1;
        case 'u':
            radix = DEC;
        integer: {
            if (size == NORMAL) {
                n = nextFormatArg<int>(args);
                value = n & 0xffffffffUL;
            } else if (size == LONG || size == LONG_LONG) {
                n = nextFormatArg<long>(args);
                value = n;
            } else if (size == SHORT) {
                n = nextFormatArg<short>(args);
                value = n & 0xffff;
            } else {
                n = 0;
                value = 0;
            }
            if (sign < 0) {
                sign = (flags & SPACE) ? ' ' : 0;
                if (flags & PLUS)
                    sign = '+';
                if (n < 0) {
                    value = -n;
                    sign = '-';
                }
            }
            length = 0;
            const char *digits;
            int mask;
            switch (radix) {
            case OCT:
                digits = kDigits;
                mask = 7;
                pad = 3;
                goto convert;
            case HEX:
                digits = ch == 'X' ? kDigits + 16 : kDigits;
                mask = 15;
                pad = 4;
            convert: {
                end = buffer + sizeof(buffer);
                p = end - 1;
                do {
                    *p-- = digits[(int)value & mask];
                    value >>= pad;
                } while (value);
                /* p is one byte before the first digit, so this counts one too
                   many and whatever the buffer held there comes out first. */
                length = end - p;
                break;
            }
            case DEC: {
                end = buffer + sizeof(buffer);
                pad = 1;
                while (pad < 19 && value >= kPowersOfTen[pad])
                    ++pad;
                length = pad;
                char *point = 0;
                if (fixed) {
                    length = 0;
                    point = end - precision - 1;
                    if (pad < precision)
                        length = precision;
                    else
                        length = pad;
                    ++length;
                    precision = -1;
                }
                p = end - length;
                pad = length - fixed;
                for (--pad; pad >= 0; --pad) {
                    unsigned long power = kPowersOfTen[pad];
                    digit = 0;
                    while (value >= power) {
                        value -= power;
                        ++digit;
                    }
                    if (p == point)
                        *p++ = '.';
                    *p++ = '0' + digit;
                }
                break;
            }
            }
            text = buffer + sizeof(buffer) - length;
            zeroes = length < precision ? precision - length : 0;
            tail = 0;
            prefixLen = prefix & 255;
            spaces = 0;
            signLen = 0;
            if (sign)
                ++signLen;
        }
        output: {
            total = (signLen + zeroes) + (length + prefixLen);
            if (total < width) {
                pad = width - total;
                if (flags & ZERO)
                    zeroes += pad;
                else if (flags & LEFT)
                    tail += pad;
                else
                    spaces += pad;
            }
            const char *cursor = text;
            while (spaces > 0) {
                PUT(' ');
                --spaces;
            }
            if (sign)
                PUT(sign);
            pad = 0;
            while (pad++ < prefixLen)
                PUT(prefix >> (pad << 3));
            while (zeroes > 0) {
                PUT('0');
                --zeroes;
            }
            while (length > 0) {
                PUT(*cursor++);
                --length;
            }
            while (tail > 0) {
                PUT(' ');
                --tail;
            }
            break;
        }
        case 'e': case 'E':
            expChar = ch;
            goto defaultPrecision;
        case 'f': case 'F':
            expChar = 0;
        defaultPrecision:
            if (precision < 0)
                precision = 6;
            goto floating;
        case 'g': case 'G':
            if (precision < 1)
                precision = 1;
            flags |= GENERAL;
            expChar = -1;
        floating: {
            int power;
            if (ch != 'F') {
                value = nextFormatArg<unsigned long>(args);
                n = value;
            } else {
                /* %F takes a float's bits from an int slot and widens them to a
                   double's bits. The shift lines up the fraction and exponent,
                   and 0x380 is the difference between the exponent biases. A
                   negative float's sign fills bits 60 to 63; adding 0xc80 instead
                   leaves only bit 63. The zero test reads bits 21 to 30, not the
                   exponent's 23 to 30, so the larger subnormals pass it and come
                   out with a wrong value. docs/assembly.md says why this block is
                   inferred to be hand-written. */
                long signMask, bias, fraction, negativeBias, nonzero;
                n = nextFormatArg<int>(args);
                __asm__ ("li      %2, 0x380\n\t"
                         "li      %4, 0xc80\n\t"
                         "dsll32  %2, %2, 20\n\t"
                         "dsll32  %4, %4, 20\n\t"
                         "sra     %1, %0, 31\n\t"
                         "dsll    %3, %0, 29\n\t"
                         "movn    %2, %4, %1\n\t"
                         "lui     %5, 0x7fe0\n\t"
                         "daddu   %3, %3, %2\n\t"
                         "and     %5, %0, %5\n\t"
                         "move    %0, $0\n\t"
                         "movn    %0, %3, %5"
                         : "+r"(n), "=&r"(signMask), "=&r"(bias), "=&r"(fraction),
                           "=&r"(negativeBias), "=&r"(nonzero));
                value = n;
            }
            sign = (flags & SPACE) ? ' ' : 0;
            if (flags & PLUS)
                sign = '+';
            if (n < 0) {
                value = (unsigned long)n << 1;
                value >>= 1;
                sign = '-';
            }
            exponent = 0;
            int places = precision + 1;
            if (value) {
                int low = 0, high = 633;
                int mid = (low + high) >> 1;
                unsigned long power = kPowerOfTenBits[mid];
                while (value != power && low != mid) {
                    if (value < power)
                        high = mid;
                    else
                        low = mid;
                    mid = (low + high) >> 1;
                    power = kPowerOfTenBits[mid];
                }
                exponent = mid - 324;
            }
            if (expChar < 0) {
                expChar = ch - 2;
                if (exponent >= -4 && exponent < precision)
                    expChar = 0;
            }
            int point;
            if (!expChar) {
                ch = exponent + places;
                point = exponent + 1;
            } else {
                ch = places;
                point = 1;
            }
            total = exponent + 324;
            if (ch > total)
                ch = total;
            const unsigned long implicit = 1UL << 52;
            int scale = (value >> 52) & 2047;
            unsigned long bits = value & (implicit - 1);
            if (scale)
                bits |= implicit;
            unsigned long fraction = bits;
            int significant = 0;
            pad = 0;
            while (ch > 0) {
                --ch;
                unsigned long powerBits = kPowerOfTenBits[total];
                digit = 0;
                power = (powerBits >> 52) & 2047;
                powerBits &= implicit - 1;
                bits = powerBits | implicit;
                if (!power)
                    bits = powerBits;
                length = scale - power;
                if (length >= 0) {
                    fraction <<= length;
                    scale -= length;
                    while (fraction >= bits) {
                        fraction -= bits;
                        ++digit;
                    }
                    if (fraction) {
                        while (fraction < implicit) {
                            fraction <<= 1;
                            --scale;
                        }
                    }
                }
                if (pad == point) {
                    significant = pad;
                    buffer[pad++] = '.';
                }
                buffer[pad++] = '0' + digit;
                if (digit)
                    significant = pad;
                --total;
            }
            spaces = 0;
            signLen = 0;
            if (sign)
                ++signLen;
            zeroes = 0;
            int trailing, expLen;
            if (!expChar) {
                int places = precision + 2;
                ch = exponent + places;
                expLen = 0;
                trailing = ch - significant;
            } else {
                trailing = 0;
                if (!(flags & GENERAL)) {
                    ch = precision + 2;
                    trailing = ch - significant;
                }
                else if ((flags & ALT) && significant == 1)
                    ++significant;
                expLen = 4;
                if (exponent < -99 || exponent > 99)
                    expLen = 5;
            }
            total = (signLen + trailing) + (expLen + significant);
            tail = 0;
            if (total < width) {
                pad = width - total;
                if (flags & ZERO)
                    zeroes += pad;
                else if (flags & LEFT)
                    tail += pad;
                else
                    spaces += pad;
            }
            while (spaces > 0) {
                PUT(' ');
                --spaces;
            }
            if (sign)
                PUT(sign);
            while (zeroes > 0) {
                PUT('0');
                --zeroes;
            }
            text = buffer;
            while (significant > 0) {
                PUT(*text++);
                --significant;
            }
            while (trailing > 0) {
                PUT('0');
                --trailing;
            }
            if (expChar) {
                if (target->put(expChar) == -1)
                    return -1;
                /* The count includes the exponent sign, but it isn't sent to put. */
                length = exponent;
                sign = '+';
                if (length < 0) {
                    sign = '-';
                    length = -length;
                }
                digit = length / 100;
                length %= 100;
                if (digit)
                    PUT('0' + digit);
                digit = length / 10;
                length %= 10;
                if (target->put('0' + digit) == -1)
                    return -1;
                if (target->put('0' + length) == -1)
                    return -1;
                count += 4;
            }
            while (tail > 0) {
                PUT(' ');
                --tail;
            }
            break;
        }
        default:
            format = start;
            break;
        }
    }
#undef PUT
    return count;
}

}

extern "C" int *getPrintFormatTargetBaseTypeInfo()
{
    if (!gPrintFormatTargetBaseTypeInfo[0])
        __rtti_user(gPrintFormatTargetBaseTypeInfo, kPrintFormatTargetBaseTypeName);
    return gPrintFormatTargetBaseTypeInfo;
}
