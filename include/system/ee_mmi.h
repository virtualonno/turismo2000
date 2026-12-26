#ifndef EE_MMI_H
#define EE_MMI_H

/* Emotion Engine R5900 128-bit multimedia integer (MMI) instructions. */

#include "ee_scalar.h"

static __inline__ ee_qword eeExtendLowBytesFromZero(unsigned int value)
{
    ee_qword result;
    __asm__ volatile ("pextlb %0, $0, %1" : "=r"(result) : "r"(value));
    return result;
}

static __inline__ ee_qword eeExtendLowHalfsFromZero(ee_qword value)
{
    ee_qword result;
    __asm__ volatile ("pextlh %0, $0, %1" : "=r"(result) : "r"(value));
    return result;
}

static __inline__ ee_qword eePackHalfsFromZero(ee_qword value)
{
    ee_qword result;
    __asm__ volatile ("ppach %0, $0, %1" : "=r"(result) : "r"(value));
    return result;
}

static __inline__ unsigned int eePackBytesFromZero(ee_qword value)
{
    unsigned int result;
    __asm__ volatile ("ppacb %0, $0, %1" : "=r"(result) : "r"(value));
    return result;
}

static __inline__ float eeLowWordToFloat(ee_qword value)
{
    float result;
    __asm__ volatile ("mtc1 %1,%0" : "=f"(result) : "r"(value));
    return result;
}

static __inline__ float eeUnpackUpperDoubleToFloat(ee_qword value, long *lower)
{
    long xy;
    ee_qword pair;
    float z;
    __asm__ volatile ("pcpyud %1,%3,%3\n\tmtc1 %1,%2"
                      : "=r"(xy), "=&r"(pair), "=f"(z) : "0"(value));
    *lower = xy;
    return z;
}

/* Packs two 64-bit halves (low in bits 0..63, high in bits 64..127) into one quadword. */
#define EE_PACK_DOUBLEWORDS(low, high) ({ \
    ee_qword _ee_packed; \
    __asm__ volatile ("pcpyld %0, %2, %1" : "=r"(_ee_packed) : "r"(low), "r"(high)); \
    _ee_packed; \
})

#endif
