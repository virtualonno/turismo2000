#ifndef EE_FPU_H
#define EE_FPU_H

/* The FPU instructions that C has no operator for. */

static __inline__ float maxFloat(float a, float b)
{
    float result;
    __asm__ volatile ("max.s %0, %1, %2" : "=f"(result) : "f"(a), "f"(b));
    return result;
}

static __inline__ float minFloat(float a, float b)
{
    float result;
    __asm__ volatile ("min.s %0, %1, %2" : "=f"(result) : "f"(a), "f"(b));
    return result;
}

/* The bounds stand in the order in which their constants are loaded. */
static __inline__ float clampFloat(float value, float high, float low)
{
    float result;
    __asm__ volatile ("max.s %0, %1, %2" : "=f"(result) : "f"(value), "f"(low));
    __asm__ volatile ("min.s %0, %0, %1" : "+f"(result) : "f"(high));
    return result;
}

static __inline__ float squareRoot(float value)
{
    float result;
    __asm__ volatile ("sqrt.s %0, %1" : "=f"(result) : "f"(value));
    return result;
}

static __inline__ float fourthRoot(float value)
{
    float root;
    __asm__ volatile ("sqrt.s %1,%1\n\tsqrt.s %0,%1" : "=f"(root), "+f"(value));
    return root;
}

static __inline__ float inverseSquareRoot(float value)
{
    float result;
    __asm__ volatile ("rsqrt.s %0, %1, %2" : "=f"(result) : "f"(1.0f), "f"(value));
    return result;
}

/* Converts a single-precision float to a 32-bit integer word in place in COP1. */
static __inline__ float eeConvertFloatToWord(float value)
{
    __asm__ volatile ("cvt.w.s %0, %0" : "+f"(value));
    return value;
}

/* Converts a single-precision float to a 32-bit integer in COP1 and moves it
   into a general-purpose register. */
static __inline__ int eeFloatToInt(float value)
{
    float converted;
    int result;
    __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                      : "=f"(converted), "=r"(result) : "f"(value));
    return result;
}

/* Reads the 32-bit FPU register word directly into a general-purpose register. */
static __inline__ int eeFloatToIntBits(float value)
{
    int bits;
    __asm__ volatile ("mfc1 %0, %1" : "=r"(bits) : "f"(value));
    return bits;
}

static __inline__ float eeIntBitsToFloat(int bits)
{
    float value;
    __asm__ volatile ("mtc1 %1, %0" : "=f"(value) : "r"(bits));
    return value;
}

#endif
