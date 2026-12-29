#ifndef IOP_SYSCLIB_H
#define IOP_SYSCLIB_H

#include "iop/types.h"

#ifndef __SIZE_TYPE__
#define __SIZE_TYPE__ unsigned int
#endif

typedef int jmp_buf[12];

#define _CTYPE_D     0x04
#define _CTYPE_PRINT 0x97

extern int setjmp(jmp_buf env);
extern void longjmp(jmp_buf env, int val);
extern unsigned char look_ctype_table(int c);
extern void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);
extern void *memmove(void *dst, const void *src, __SIZE_TYPE__ n);
extern void *memset(void *s, int c, __SIZE_TYPE__ n);
extern void bcopy(const void *src, void *dst, __SIZE_TYPE__ n);
extern void bzero(void *dst, __SIZE_TYPE__ n);
extern int sprintf(char *buf, const char *fmt, ...);
extern char *strcat(char *dst, const char *src);
extern int strcmp(const char *s1, const char *s2);
extern char *strcpy(char *dst, const char *src);
extern __SIZE_TYPE__ strlen(const char *s);
extern int strncmp(const char *s1, const char *s2, __SIZE_TYPE__ n);
extern char *strncpy(char *dst, const char *src, __SIZE_TYPE__ n);
extern long strtol(const char *nptr, char **endptr, int base);

#define isdigit(c) (look_ctype_table(c) & _CTYPE_D)
#define isprint(c) ((look_ctype_table(c) & _CTYPE_PRINT) != 0)

#endif /* IOP_SYSCLIB_H */
