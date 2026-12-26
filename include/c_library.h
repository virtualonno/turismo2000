#ifndef C_LIBRARY_H
#define C_LIBRARY_H

/* What the game takes from the C library. sprintf is its own: sprintf.cpp. */

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
char *strcpy(char *destination, const char *source);
__SIZE_TYPE__ strlen(const char *string);
int printf(const char *format, ...);
int sprintf(char *buffer, const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif
