#ifndef PRINT_FORMAT_H
#define PRINT_FORMAT_H

namespace pdistd {
/* Receives the characters formatToTarget produces, one at a time. */
class PrintFormatTargetBase {
public:
    PrintFormatTargetBase();
    virtual ~PrintFormatTargetBase();
    /* Returning -1 stops the formatter. */
    virtual int put(int character);
};

/* Returns the number of characters, or -1 if the target stopped it. */
extern "C" int formatToTarget(PrintFormatTargetBase *target, const char *format, void *arguments);

}

/* Unlike the C library's, this doesn't end the string with a NUL. */
extern "C" int vsprintf(char *buffer, const char *format, void *arguments);

#endif
