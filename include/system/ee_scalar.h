#ifndef EE_SCALAR_H
#define EE_SCALAR_H

/* EABI64 has 32-bit pointers and 64-bit long. Keep word sizes when
   inspecting the records on a host with a 32-bit long. */
#if defined(__SIZEOF_LONG__) && __SIZEOF_LONG__ == 4
typedef unsigned long long ee_u64;
typedef long long ee_s64;
#else
typedef unsigned long ee_u64;
typedef long ee_s64;
#endif
typedef char ee_scalar64_size_check[(sizeof(ee_u64) == 8 && sizeof(ee_s64) == 8) ? 1 : -1];
typedef unsigned int ee_qword __attribute__((mode(TI)));

/* Transfer COP1 bits without a numeric conversion. */
static __inline__ float as_f32(unsigned int word)
{
    union { unsigned int u; float f; } value;
    value.u = word;
    return value.f;
}

static __inline__ unsigned int as_u32(float number)
{
    union { unsigned int u; float f; } value;
    value.f = number;
    return value.u;
}

/* Files from the disc hold pointers that are right for the address in their base field.
   This moves one of them by the distance from there to where the file is now. */
#define RELOCATE(pointer, distance) \
    do { \
        (pointer) = (__typeof__(pointer))((char *)(pointer) + (distance)); \
    } while (0)

#endif
