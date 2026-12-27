#ifndef C_LIBRARY_H
#define C_LIBRARY_H

/* What the game takes from the C library. sprintf is its own: sprintf.cpp. */

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *destination, const void *src, __SIZE_TYPE__ size);
void *memset(void *destination, int value, __SIZE_TYPE__ size);
char *strcpy(char *destination, const char *source);
char *strncpy(char *destination, const char *source, __SIZE_TYPE__ count);
__SIZE_TYPE__ strlen(const char *string);
int printf(const char *format, ...);
int sprintf(char *buffer, const char *format, ...);
void abort(void);
void exit(int status) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif
