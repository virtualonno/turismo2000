#ifndef EE_VU0_H
#define EE_VU0_H

/* Emotion Engine VU0 (COP2) macro-mode hardware helpers. */

#include "ee_scalar.h"

static __inline__ void vu0Nop(void)
{
    __asm__ volatile ("vnop");
}

static __inline__ void vu0NopBarrier(void)
{
    __asm__ volatile ("vnop" : : : "memory");
}

static __inline__ unsigned int vu0ReadVpuStat(void)
{
    unsigned int status;
    __asm__ volatile ("cfc2.ni %0, $vi29" : "=r"(status));
    return status;
}

static __inline__ unsigned int vu0ReadFbrst(void)
{
    unsigned int status;
    __asm__ volatile ("cfc2.ni %0, $vi28" : "=r"(status));
    return status;
}

static __inline__ void vu0WriteFbrst(unsigned int status)
{
    __asm__ volatile ("ctc2.ni %0, $vi28" : : "r"(status));
}

#define EE_VU0_STORE_DEPTH_Z_I(val, slot, lane) \
    __asm__ volatile ("mfc1 %0, %1\n\tpexew %0, %0\n\tqmtc2.i %0, $vf1\n\t" \
                      "addiu %0, $0, %2\n\tctc2.ni %0, $vi10\n\tvsqi.z $vf1, ($vi10++)" \
                      : "=r"(lane) : "f"(val), "i"(slot) : "memory")

#define EE_VU0_STORE_DEPTH_Z_NI(val, slot, lane) \
    __asm__ volatile ("mfc1 %0, %1\n\tpexew %0, %0\n\tqmtc2.ni %0, $vf1\n\t" \
                      "addiu %0, $0, %2\n\tctc2.ni %0, $vi10\n\tvsqi.z $vf1, ($vi10++)" \
                      : "=r"(lane) : "f"(val), "i"(slot) : "memory")

#define EE_VU0_STORE_XY(addr, x, y) do { \
    int lo, hi; \
    __asm__ volatile ("mfc1 %0, %2\n\tmfc1 %1, %3\n\tpextlw %0, %1, %0\n\t" \
                      "qmtc2.ni %0, $vf1\n\tli %0, %4\n\tctc2.ni %0, $vi10\n\t" \
                      "vsqi.xy $vf1, ($vi10++)" \
                      : "=r"(lo), "=r"(hi) : "f"(x), "f"(y), "i"(addr) : "memory"); \
} while (0)

static __inline__ ee_qword vu0UnpackRgbaUnit(unsigned int color)
{
    ee_qword rgba;
    __asm__ volatile (
        "pextlb %0, $0, %1\n\t"
        "pextlh %0, $0, %0\n\t"
        "vnop\n\t"
        "qmtc2.ni %0, $vf1\n\t"
        "vitof0.xyzw $vf1, $vf1\n\t"
        "li %0, %2\n\t"
        "qmtc2.ni %0, $vf2\n\t"
        "vmulx.xyzw $vf1, $vf1, $vf2x\n\t"
        "qmfc2.ni %0, $vf1"
        : "=r"(rgba) : "r"(color), "i"(0x3b808081));
    return rgba;
}

static __inline__ unsigned int vu0ScaleColorToGs128(unsigned int color)
{
    ee_qword expanded;
    unsigned int result;
    __asm__ volatile ("pextlb %0, $0, %1" : "=r"(expanded) : "r"(color));
    __asm__ volatile ("pextlh %0, $0, %1" : "=r"(expanded) : "r"(expanded));
    __asm__ volatile ("qmtc2.i %0, $vf1" : : "r"(expanded));
    __asm__ volatile ("qmtc2 %0, $vf2" : : "r"(0x3b808081)); /* 1/255 */
    __asm__ volatile ("vitof0.xyzw $vf1, $vf1");
    __asm__ volatile ("qmtc2 %0, $vf3" : : "r"(0x43000000)); /* 128 */
    __asm__ volatile ("vmulx.xyzw $vf1, $vf1, $vf2x");
    __asm__ volatile ("qmtc2 %0, $vf2" : : "r"(0x3f000000)); /* 0.5 */
    __asm__ volatile ("vmulx.xyzw $vf1, $vf1, $vf3x");
    __asm__ volatile ("vaddx.xyzw $vf1, $vf1, $vf2x");
    __asm__ volatile ("vftoi0.xyzw $vf1, $vf1");
    __asm__ volatile ("qmfc2 %0, $vf1" : "=r"(expanded));
    __asm__ volatile ("ppach %0, $0, %1" : "=r"(expanded) : "r"(expanded));
    __asm__ volatile ("ppacb %0, $0, %1" : "=r"(result) : "r"(expanded));
    return result;
}

#define EE_VU0_LOAD_VF2_NI(vec) \
    __asm__ volatile ("vnop" : : : "memory"); \
    __asm__ volatile ("qmtc2.ni %0,$vf2" : : "r"(vec))

static __inline__ void vu0TransformVf2ByCurMatrix(void)
{
    __asm__ volatile (
        "vmulax.xyzw ACC,$vf28,$vf2x\n\t"
        "vmadday.xyzw ACC,$vf29,$vf2y\n\t"
        "vmaddaz.xyzw ACC,$vf30,$vf2z\n\t"
        "vmaddw.xyzw $vf2,$vf31,$vf2w");
}

static __inline__ void vu0NormalizeLightVector(void)
{
    __asm__ volatile (
        "vmul.xyzw $vf1,$vf2,$vf2\n\t"
        "vaddy.x $vf1,$vf1,$vf1y\n\t"
        "vaddz.x $vf1,$vf1,$vf1z\n\t"
        "vrsqrt Q,$vf0w,$vf1x\n\t"
        "vwaitq\n\t"
        "vmulq.xyzw $vf2,$vf2,Q");
}

#define EE_VU0_STORE_VF2_MEM(destination) do { \
    __asm__ volatile ("sqc2 $vf2,0(%0)" : : "r"(&(destination)) : "memory"); \
} while (0)

#define EE_VU0_STORE_FOG_RANGE(offsetSlot, scaleSlot, limitsSlot, levelPlus, inverse, start, value) \
    __asm__ volatile ( \
        "mfc1 %0,%1\n\t" \
        "pextlw %0,%0,%0\n\t" \
        "pextlw %0,%0,%0\n\t" \
        "vnop\n\t" \
        "qmtc2.ni %0,$vf1\n\t" \
        : "=r"(value) : "f"(levelPlus)); \
    __asm__ volatile ("ctc2.ni %0,$vi1\n\tvsqi.w $vf1,($vi1++)" \
                      : : "r"(offsetSlot) : "memory"); \
    __asm__ volatile ( \
        "mfc1 %0,%1\n\t" \
        "pextlw %0,%0,%0\n\t" \
        "pextlw %0,%0,%0\n\t" \
        "qmtc2.ni %0,$vf1\n\t" \
        : "=r"(value) : "f"(inverse)); \
    __asm__ volatile ("addiu %0,$0,%1\n\tctc2.ni %0,$vi1\n\tvsqi.w $vf1,($vi1++)" \
                      : "=r"(value) : "i"(scaleSlot) : "memory"); \
    __asm__ volatile ( \
        "mfc1 %0,%1\n\t" \
        "pextlw %0,%0,%0\n\t" \
        "pextlw %0,%0,%0\n\t" \
        "qmtc2.ni %0,$vf1\n\t" \
        : "=r"(value) : "f"(start)); \
    __asm__ volatile ("ctc2.ni %0,$vi1\n\tvsqi.w $vf1,($vi1++)" \
                      : : "r"(limitsSlot) : "memory")

static __inline__ void vu0InitVertexDepthRegisters(float distance)
{
    int bits;
    __asm__ volatile ("vmove.xyzw $vf2, $vf0\n\t"
                      "vsubw.xyzw $vf3, $vf0, $vf0w");
    __asm__ volatile ("mfc1 %0, %1\n\t"
                      "qmtc2.ni %0, $vf1\n\t"
                      "vsubx.z $vf2, $vf2, $vf1x\n\t"
                      "vmulax.xyzw ACC, $vf20, $vf2x\n\t"
                      "vmadday.xyzw ACC, $vf21, $vf2y\n\t"
                      "vmaddaz.xyzw ACC, $vf22, $vf2z\n\t"
                      "vmaddw.xyzw $vf1, $vf23, $vf2w" : "=r"(bits) : "f"(distance));
}

#define EE_VU0_LOAD_SLOT_VF21(slot) do { \
    __asm__ volatile ("ctc2.ni %0, $vi10\n\t" \
                      "vlqi.xyzw $vf21, ($vi10++)\n\t" \
                      "vnop\n\t" \
                      "vnop" : : "r"(slot) : "memory"); \
} while (0)

#define EE_VU0_LOAD_SLOT_VF23(slot) do { \
    __asm__ volatile ("ctc2.ni %0, $vi10\n\t" \
                      "vlqi.xyzw $vf23, ($vi10++)\n\t" \
                      "vnop\n\t" \
                      "vnop" : : "r"(slot) : "memory"); \
} while (0)

#define EE_VU0_LOAD_SLOT_VF22(slot) do { \
    __asm__ volatile ("ctc2.ni %0, $vi10\n\t" \
                      "vlqi.xyzw $vf22, ($vi10++)\n\t" \
                      "vnop\n\t" \
                      "vnop" : : "r"(slot) : "memory"); \
} while (0)

#define EE_VU0_LOAD_SLOT_VF20(slot) do { \
    __asm__ volatile ("ctc2.ni %0, $vi10\n\t" \
                      "vlqi.xyzw $vf20, ($vi10++)\n\t" \
                      "vnop\n\t" \
                      "vnop" : : "r"(slot) : "memory"); \
} while (0)

static __inline__ void vu0SetUnitClipScale(void)
{
    __asm__ volatile ("vmove.w $vf20, $vf0\n\t"
                      "vaddw.xyz $vf20, $vf0, $vf0w");
}

static __inline__ long vu0FinalizeVertexDepthZw(void)
{
    unsigned long bias;
    long zw;
    __asm__ volatile ("lui %0, 0x4500\n\t"
                      "dsll32 %0, %0, 0\n\t"
                      "pcpyld %0, %0, %0\n\t"
                      "qmtc2.ni %0, $vf19" : "=r"(bias));
    __asm__ volatile ("vadd.xyzw $vf19, $vf19, $vf22\n\t"
                      "vdiv Q, $vf0w, $vf1w\n\t"
                      "vmini.xyzw $vf1, $vf1, $vf21\n\t"
                      "vwaitq\n\t"
                      "vmulq.xyzw $vf1, $vf1, Q\n\t"
                      "vminiw.z $vf1, $vf1, $vf0w\n\t"
                      "vmaxx.z $vf1, $vf1, $vf3x\n\t"
                      "vmulaw.xyzw ACC, $vf22, $vf0w\n\t"
                      "vmadd.xyzw $vf1, $vf1, $vf23\n\t"
                      "vftoi0.xyzw $vf1, $vf1\n\t"
                      "qmfc2.ni %0, $vf1\n\t"
                      "pcpyud %0, %0, $0" : "=r"(zw));
    return zw;
}

static __inline__ int vu0ClipCornerSplit(long xy, int z)
{
    ee_qword input;
    int hi;
    __asm__ volatile ("pcpyld %0,%2,%1" : "=r"(input) : "r"(xy), "0"(z));
    __asm__ volatile ("qmtc2.ni %0,$vf1\n\t"
                      "vmulax ACC,$vf24,$vf1x\n\t"
                      "vmadday ACC,$vf25,$vf1y\n\t"
                      "vmaddaz ACC,$vf26,$vf1z\n\t"
                      "vmaddw $vf1,$vf27,$vf0w\n\t"
                      "vclipw $vf1,$vf1w\n\t"
                      : : "r"(input));
    __asm__ volatile ("vnop");
    __asm__ volatile ("vnop");
    __asm__ volatile ("vnop");
    __asm__ volatile ("vnop");
    __asm__ volatile ("cfc2.ni %0,$18" : "=r"(hi));
    return hi;
}

static __inline__ int vu0ClipCornerFused(long xy, int z)
{
    int lo, hi;
    __asm__ volatile ("pcpyld %1,%1,%0\n\t"
                      "qmtc2.ni %1,$vf1\n\t"
                      "vmulax ACC,$vf24,$vf1x\n\t"
                      "vmadday ACC,$vf25,$vf1y\n\t"
                      "vmaddaz ACC,$vf26,$vf1z\n\t"
                      "vmaddw $vf1,$vf27,$vf0w\n\t"
                      "vclipw $vf1,$vf1w\n\t"
                      "vnop\n\tvnop\n\tvnop\n\tvnop\n\t"
                      "cfc2.ni %0,$18"
                      : "=r"(lo), "=r"(hi) : "0"(xy), "1"(z) : "memory");
    return lo;
}

static __inline__ float vu0ProjectCornerX(long xy, int z)
{
    ee_qword input;
    union { int bits; float x; } projected;
    __asm__ ("pcpyld %0,%2,%1" : "=r"(input) : "r"(xy), "0"(z));
    __asm__ volatile ("qmtc2.ni %0,$vf1\n\t"
                      "vmulax ACC,$vf24,$vf1x\n\t"
                      "vmadday ACC,$vf25,$vf1y\n\t"
                      "vmaddaz ACC,$vf26,$vf1z\n\t"
                      "vmaddw $vf1,$vf27,$vf0w\n\t"
                      "vdiv Q,$vf0w,$vf1w\n\t"
                      "vmini $vf1,$vf1,$vf21\n\t"
                      "vwaitq\n\t"
                      "vmulq $vf1,$vf1,Q" : : "r"(input));
    __asm__ volatile ("qmfc2.ni %0,$vf1" : "=r"(projected.bits));
    return projected.x;
}

/* Matrix mode transfer and VU0 matrix stack operations. */
#define EE_VU0_STORE_CUR_MATRIX(base) { \
    __asm__ volatile ("ctc2 %0, $vi10" : : "r"(base)); \
    __asm__ volatile ("vsqi $vf28, ($vi10++)"); \
    __asm__ volatile ("vsqi $vf29, ($vi10++)"); \
    __asm__ volatile ("vsqi $vf30, ($vi10++)"); \
    __asm__ volatile ("vsqi $vf31, ($vi10++)"); \
    __asm__ volatile ("vnop"); \
    __asm__ volatile ("vnop"); \
}

#define EE_VU0_LOAD_CUR_MATRIX(base) { \
    __asm__ volatile ("ctc2 %0, $vi10" : : "r"(base)); \
    __asm__ volatile ("vlqi $vf28, ($vi10++)"); \
    __asm__ volatile ("vlqi $vf29, ($vi10++)"); \
    __asm__ volatile ("vlqi $vf30, ($vi10++)"); \
    __asm__ volatile ("vlqi $vf31, ($vi10++)"); \
    __asm__ volatile ("vnop"); \
    __asm__ volatile ("vnop"); \
}

static __inline__ void vu0PushModelviewMatrix(void)
{
    __asm__ volatile ("vsqi $vf28, ($vi11++)");
    __asm__ volatile ("vsqi $vf29, ($vi11++)");
    __asm__ volatile ("vsqi $vf30, ($vi11++)");
    __asm__ volatile ("vsqi $vf31, ($vi11++)");
}

static __inline__ void vu0PushProjectionMatrix(void)
{
    __asm__ volatile ("vsqi $vf28, ($vi12++)");
    __asm__ volatile ("vsqi $vf29, ($vi12++)");
    __asm__ volatile ("vsqi $vf30, ($vi12++)");
    __asm__ volatile ("vsqi $vf31, ($vi12++)");
}

static __inline__ void vu0PushTextureMatrix(void)
{
    __asm__ volatile ("vsqi $vf28, ($vi13++)");
    __asm__ volatile ("vsqi $vf29, ($vi13++)");
    __asm__ volatile ("vsqi $vf30, ($vi13++)");
    __asm__ volatile ("vsqi $vf31, ($vi13++)");
}

static __inline__ void vu0PopModelviewMatrix(void)
{
    __asm__ volatile ("vlqd $vf31, (--$vi11)");
    __asm__ volatile ("vlqd $vf30, (--$vi11)");
    __asm__ volatile ("vlqd $vf29, (--$vi11)");
    __asm__ volatile ("vlqd $vf28, (--$vi11)");
}

static __inline__ void vu0PopProjectionMatrix(void)
{
    __asm__ volatile ("vlqd $vf31, (--$vi12)");
    __asm__ volatile ("vlqd $vf30, (--$vi12)");
    __asm__ volatile ("vlqd $vf29, (--$vi12)");
    __asm__ volatile ("vlqd $vf28, (--$vi12)");
}

static __inline__ void vu0PopTextureMatrix(void)
{
    __asm__ volatile ("vlqd $vf31, (--$vi13)");
    __asm__ volatile ("vlqd $vf30, (--$vi13)");
    __asm__ volatile ("vlqd $vf29, (--$vi13)");
    __asm__ volatile ("vlqd $vf28, (--$vi13)");
}

/* Sine/cosine extraction from VU0 vf1 and reflection/environment basis transforms. */
static __inline__ float vu0ReadVf1XInterlocked(void)
{
    float result;
    __asm__ volatile ("qmfc2.i %0, $vf1" : "=r"(result));
    return result;
}

static __inline__ float vu0ReadVf1YInterlocked(void)
{
    unsigned long pair;
    float result;
    __asm__ volatile ("qmfc2.i %0, $vf1" : "=r"(pair));
    __asm__ volatile ("mtc1 %1, %0" : "=f"(result) : "r"(pair >> 32));
    return result;
}

#define EE_VU0_INVERT_MODELVIEW_FOR_REFLECTION(x, y, z, lo, hi, upper) \
    __asm__ volatile ("vsub.xyz $vf23, $vf0, $vf23"); \
    __asm__ volatile ("qmfc2 %0, $vf20\n\t" \
                      "qmfc2 %1, $vf21\n\t" \
                      "qmfc2 %2, $vf22\n\t" \
                      "pextlw %3, %1, %0\n\t" \
                      "pextuw %4, %1, %0\n\t" \
                      "pextlw %5, $0, %2\n\t" \
                      "pextuw %2, $0, %2\n\t" \
                      "pcpyld %0, %5, %3\n\t" \
                      "pcpyud %1, %3, %5\n\t" \
                      "pcpyld %2, %2, %4\n\t" \
                      "qmtc2 %0, $vf1\n\t" \
                      "qmtc2 %1, $vf2\n\t" \
                      "qmtc2 %2, $vf3" \
                      : "=r"(x), "=r"(y), "=r"(z), "=r"(lo), "=r"(hi), "=r"(upper)); \
    __asm__ volatile ("vmulax.xyz ACC, $vf1, $vf23x"); \
    __asm__ volatile ("vmadday.xyz ACC, $vf2, $vf23y"); \
    __asm__ volatile ("vmaddz.xyz $vf23, $vf3, $vf23z"); \
    __asm__ volatile ("vmulax ACC, $vf1, $vf0x"); \
    __asm__ volatile ("vmadday ACC, $vf2, $vf0y"); \
    __asm__ volatile ("vmaddaz ACC, $vf3, $vf0z"); \
    __asm__ volatile ("vmaddw $vf23, $vf23, $vf0w")

static __inline__ void vu0ComposeCurWith20To23(void)
{
    __asm__ volatile ("vmulax ACC, $vf28, $vf20x");
    __asm__ volatile ("vmadday ACC, $vf29, $vf20y");
    __asm__ volatile ("vmaddaz ACC, $vf30, $vf20z");
    __asm__ volatile ("vmaddw $vf1, $vf31, $vf20w");
    __asm__ volatile ("vmulax ACC, $vf28, $vf21x");
    __asm__ volatile ("vmadday ACC, $vf29, $vf21y");
    __asm__ volatile ("vmaddaz ACC, $vf30, $vf21z");
    __asm__ volatile ("vmaddw $vf2, $vf31, $vf21w");
    __asm__ volatile ("vmulax ACC, $vf28, $vf22x");
    __asm__ volatile ("vmadday ACC, $vf29, $vf22y");
    __asm__ volatile ("vmaddaz ACC, $vf30, $vf22z");
    __asm__ volatile ("vmaddw $vf3, $vf31, $vf22w");
    __asm__ volatile ("vmulax ACC, $vf28, $vf23x");
    __asm__ volatile ("vmadday ACC, $vf29, $vf23y");
    __asm__ volatile ("vmaddaz ACC, $vf30, $vf23z");
    __asm__ volatile ("vmaddw $vf31, $vf31, $vf23w");
    __asm__ volatile ("vmulw $vf28, $vf1, $vf0w");
    __asm__ volatile ("vmulw $vf29, $vf2, $vf0w");
    __asm__ volatile ("vmulw $vf30, $vf3, $vf0w");
}

#define EE_VU0_TRANSPOSE_20_22_IN_PLACE(x, hi, z, lo, y) \
    __asm__ volatile ("vsub.xyz $vf23, $vf0, $vf23"); \
    __asm__ volatile ("qmfc2 %0, $vf20\n\t" \
                      "qmfc2 %4, $vf21\n\t" \
                      "qmfc2 %2, $vf22\n\t" \
                      "pextlw %3, %4, %0\n\t" \
                      "pextuw %1, %4, %0\n\t" \
                      "pextlw %4, $0, %2\n\t" \
                      "pextuw %2, $0, %2\n\t" \
                      "pcpyld %0, %4, %3\n\t" \
                      "pcpyud %4, %3, %4\n\t" \
                      "pcpyld %2, %2, %1\n\t" \
                      "qmtc2 %0, $vf20\n\t" \
                      "qmtc2 %4, $vf21\n\t" \
                      "qmtc2 %2, $vf22" \
                      : "=r"(x), "=r"(hi), "=r"(z), "=r"(lo), "=r"(y)); \
    __asm__ volatile ("vmulax.xyz ACC, $vf20, $vf23x"); \
    __asm__ volatile ("vmadday.xyz ACC, $vf21, $vf23y"); \
    __asm__ volatile ("vmaddz.xyz $vf23, $vf22, $vf23z")

static __inline__ void vu0ApplyEnvTexCoordBasis(void)
{
    __asm__ volatile ("vmulax ACC, $vf20, $vf0x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf0y");
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf0z");
    __asm__ volatile ("vmaddw $vf16, $vf23, $vf0w");
    __asm__ volatile ("vsub $vf22, $vf0, $vf0");
    __asm__ volatile ("vsub $vf20, $vf0, $vf0");
    __asm__ volatile ("vmove $vf23, $vf0");
    __asm__ volatile ("vmr32 $vf21, $vf0");
    __asm__ volatile ("vsubw.y $vf22, $vf22, $vf0w");
    __asm__ volatile ("vaddw.x $vf20, $vf20, $vf0w");
    __asm__ volatile ("vmulax ACC, $vf20, $vf28x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf28y");
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf28z");
    __asm__ volatile ("vmaddw $vf1, $vf23, $vf28w");
    __asm__ volatile ("vmulax ACC, $vf20, $vf29x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf29y");
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf29z");
    __asm__ volatile ("vmaddw $vf2, $vf23, $vf29w");
    __asm__ volatile ("vmulax ACC, $vf20, $vf30x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf30y");
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf30z");
    __asm__ volatile ("vmaddw $vf3, $vf23, $vf30w");
    __asm__ volatile ("vmulax ACC, $vf20, $vf31x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf31y");
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf31z");
    __asm__ volatile ("vmaddw $vf23, $vf23, $vf31w");
    __asm__ volatile ("vmulw $vf20, $vf1, $vf0w");
    __asm__ volatile ("vmulw $vf21, $vf2, $vf0w");
    __asm__ volatile ("vmulw $vf22, $vf3, $vf0w");
    __asm__ volatile ("vmove $vf23, $vf16");
}

/* Light list, vector, and color accumulation helpers. */
static __inline__ void vu0LoadVf1(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf1, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf2(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf2, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf3(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf3, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf4(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf4, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf5(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf5, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf6(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf6, 0(%0)" : : "r"(ptr));
}

#define EE_VU0_LOAD_VF7(ptr) __asm__ volatile ("lqc2 $vf7, 0(%0)" : : "r"(ptr))
#define EE_VU0_LOAD_VF8(ptr) __asm__ volatile ("lqc2 $vf8, 0(%0)" : : "r"(ptr))

static __inline__ void vu0LoadVf7(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf7, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf8(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf8, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf9(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf9, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0LoadVf10(const float *ptr)
{
    __asm__ volatile ("lqc2 $vf10, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0StoreVf1(float *ptr)
{
    __asm__ volatile ("sqc2 $vf1, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0StoreVf4(float *ptr)
{
    __asm__ volatile ("sqc2 $vf4, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0StoreVf5(float *ptr)
{
    __asm__ volatile ("sqc2 $vf5, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0StoreVf6(float *ptr)
{
    __asm__ volatile ("sqc2 $vf6, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0StoreVf7(float *ptr)
{
    __asm__ volatile ("sqc2 $vf7, 0(%0)" : : "r"(ptr));
}

static __inline__ void vu0AddVf1Vf2(void)
{
    __asm__ volatile ("vadd.xyzw $vf1, $vf1, $vf2");
}

#define EE_VU0_LOAD_VF2(vector) do { \
    __asm__ volatile ("lqc2 $vf2, 0(%0)" : : "r"(vector)); \
} while (0)

#define EE_VU0_STORE_VF2(vector) do { \
    __asm__ volatile ("sqc2 $vf2, 0(%0)" : : "r"(vector)); \
} while (0)

#define EE_VU0_TRANSFORM_VF2() do { \
    __asm__ volatile ("vmulax ACC, $vf20, $vf2x"); \
    __asm__ volatile ("vmadday ACC, $vf21, $vf2y"); \
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf2z"); \
    __asm__ volatile ("vmaddw $vf2, $vf23, $vf2w"); \
} while (0)

#define EE_VU0_NORMALIZE_VF2() do { \
    __asm__ volatile ("vmul $vf3, $vf2, $vf2"); \
    __asm__ volatile ("vaddy.x $vf3, $vf3, $vf3y"); \
    __asm__ volatile ("vaddz.x $vf3, $vf3, $vf3z"); \
    __asm__ volatile ("vrsqrt Q, $vf0w, $vf3x"); \
    __asm__ volatile ("vwaitq"); \
    __asm__ volatile ("vmulq $vf2, $vf2, Q"); \
} while (0)

static __inline__ void vu0InitViewDirection(void)
{
    __asm__ volatile ("vsub.xyw $vf2, $vf0, $vf0");
    __asm__ volatile ("vsubw.z $vf2, $vf0, $vf0w");
    __asm__ volatile ("vmulax ACC, $vf20, $vf0x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf0y");
    __asm__ volatile ("vmaddaz ACC, $vf22, $vf0z");
    __asm__ volatile ("vmaddw $vf1, $vf23, $vf0w");
    __asm__ volatile ("vmulax ACC, $vf20, $vf2x");
    __asm__ volatile ("vmadday ACC, $vf21, $vf2y");
    __asm__ volatile ("vmaddz $vf2, $vf22, $vf2z");
}

#define EE_VU0_MULTIPLY_EXTRA_LIGHT(diffuse, specular, materialDiffuse, materialSpecular) \
    __asm__ volatile ("lqc2 $vf5, 0(%0)" : : "r"(diffuse)); \
    __asm__ volatile ("lqc2 $vf6, 0(%0)" : : "r"(specular)); \
    __asm__ volatile ("vmul.xyzw $vf5, $vf5, $vf3"); \
    __asm__ volatile ("vmul.xyzw $vf6, $vf6, $vf4"); \
    __asm__ volatile ("sqc2 $vf5, 0(%0)" : : "r"(materialDiffuse)); \
    __asm__ volatile ("sqc2 $vf6, 0(%0)" : : "r"(materialSpecular))

#define EE_VU0_COMBINE_LIT_COLORS(lightAmbient, d0, d1, d2, d3, litAmbient, l0, l1, l2, l3) \
    __asm__ volatile ("lqc2 $vf4, 0(%0)" : : "r"(lightAmbient)); \
    __asm__ volatile ("vmulaw.xyzw ACC, $vf1, $vf0w"); \
    __asm__ volatile ("vmadd.xyzw $vf1, $vf2, $vf4"); \
    __asm__ volatile ("lqc2 $vf4, 0(%0)" : : "r"(d0)); \
    __asm__ volatile ("lqc2 $vf5, 0(%0)" : : "r"(d1)); \
    __asm__ volatile ("lqc2 $vf6, 0(%0)" : : "r"(d2)); \
    __asm__ volatile ("lqc2 $vf7, 0(%0)" : : "r"(d3)); \
    __asm__ volatile ("vmul.xyzw $vf4, $vf4, $vf3"); \
    __asm__ volatile ("vmul.xyzw $vf5, $vf5, $vf3"); \
    __asm__ volatile ("vmul.xyzw $vf6, $vf6, $vf3"); \
    __asm__ volatile ("vmul.xyzw $vf7, $vf7, $vf3"); \
    __asm__ volatile ("vmini.w $vf1, $vf1, $vf0"); \
    __asm__ volatile ("vmini.w $vf4, $vf1, $vf0"); \
    __asm__ volatile ("vmini.w $vf5, $vf1, $vf0"); \
    __asm__ volatile ("vmini.w $vf6, $vf1, $vf0"); \
    __asm__ volatile ("vmini.w $vf7, $vf1, $vf0"); \
    __asm__ volatile ("sqc2 $vf1, 0(%0)" : : "r"(litAmbient)); \
    __asm__ volatile ("sqc2 $vf4, 0(%0)" : : "r"(l0)); \
    __asm__ volatile ("sqc2 $vf5, 0(%0)" : : "r"(l1)); \
    __asm__ volatile ("sqc2 $vf6, 0(%0)" : : "r"(l2)); \
    __asm__ volatile ("sqc2 $vf7, 0(%0)" : : "r"(l3))

/* Sprite / flare / glow disc VU0 helpers. */
#define EE_VU0_FTOI4_VF12_FROM_VF5() \
    __asm__ volatile ("vftoi4 $vf12,$vf5")

#define EE_VU0_STORE_VF12_MEM(destination) \
    __asm__ volatile ("sqc2 $vf12,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_OFFSET_FLARE_VF7() \
    __asm__ volatile ("vmulz.xy $vf7,$vf7,$vf7z\n\t" \
                      "vmul $vf7,$vf7,$vf11\n\t" \
                      "vadd.xy $vf12,$vf5,$vf7\n\t" \
                      "vmove.zw $vf12,$vf5\n\t" \
                      "vftoi4 $vf12,$vf12")

#define EE_VU0_OFFSET_FLARE_VF8() \
    __asm__ volatile ("vmulz.xy $vf8,$vf8,$vf8z\n\t" \
                      "vmul $vf8,$vf8,$vf11\n\t" \
                      "vadd.xy $vf12,$vf5,$vf8\n\t" \
                      "vmove.zw $vf12,$vf5\n\t" \
                      "vftoi4 $vf12,$vf12")

#define EE_VU0_EXPAND_COLOR_INPLACE_VF12(color) \
    __asm__ volatile ("pextlb %0,%0,%0\n\tpextlh %0,%0,%0\n\tqmtc2 %0,$vf12" : "+r"(color))

#define EE_VU0_EXPAND_COLOR_VF12(expanded, c) \
    __asm__ volatile ("pextlb %0,%1,%1\n\t" \
                      "pextlh %0,%0,%0\n\t" \
                      "qmtc2 %0,$vf12" : "=r"(expanded) : "r"(c))

#define EE_VU0_INIT_FAN_RADIUS_VF7(radius) \
    __asm__ volatile ("qmtc2 %0,$vf7\n\t" \
                      "vsub.yzw $vf7,$vf0,$vf0" : : "r"(radius))

#define EE_VU0_MAKE_FAN_VERTEX_VF12() \
    __asm__ volatile ("vmul $vf12,$vf7,$vf11\n\t" \
                      "vadd $vf12,$vf5,$vf12\n\t" \
                      "vftoi4 $vf12,$vf12")

#define EE_VU0_ROTATE_FAN_STEP_VF7() \
    __asm__ volatile ("vmulax ACC,$vf9,$vf7x\n\t" \
                      "vmaddy $vf7,$vf10,$vf7y")

static __inline__ float vu0LoadProjectionAndComputeScreenScale(int projSlot)
{
    float screenScale;
    __asm__ volatile ("ctc2.ni %0,$10\n\t"
                      "vlqi $vf24,($vi10++)\n\t"
                      "vlqi $vf25,($vi10++)\n\t"
                      "vlqi $vf26,($vi10++)\n\t"
                      "vlqi $vf27,($vi10++)\n\t"
                      "vnop\n\tvnop" : : "r"(projSlot));
    __asm__ volatile ("vadd.x $vf11,$vf0,$vf23\n\t"
                      "vsub.y $vf11,$vf0,$vf23\n\t"
                      "vsub.zw $vf11,$vf0,$vf0\n\t"
                      "vmul.x $vf11,$vf11,$vf24\n\t"
                      "vmul.y $vf11,$vf11,$vf25\n\t"
                      "qmfc2.ni %0,$vf11" : "=r"(screenScale));
    return screenScale;
}

#define EE_VU0_LOAD_CLIP_VF21(slot) do { \
    __asm__ volatile ("ctc2.ni %0,$vi10\n\t" \
                      "vlqi $vf21,($vi10++)\n\t" \
                      "vnop\n\tvnop" : : "r"(slot)); \
} while (0)

#define EE_VU0_LOAD_CLIP_VF23(slot) do { \
    __asm__ volatile ("ctc2.ni %0,$vi10\n\t" \
                      "vlqi $vf23,($vi10++)\n\t" \
                      "vnop\n\tvnop" : : "r"(slot)); \
} while (0)

#define EE_VU0_LOAD_CLIP_VF22(slot) do { \
    __asm__ volatile ("ctc2.ni %0,$vi10\n\t" \
                      "vlqi $vf22,($vi10++)\n\t" \
                      "vnop\n\tvnop" : : "r"(slot)); \
} while (0)

#define EE_VU0_LOAD_CLIP_VF20(slot) do { \
    __asm__ volatile ("ctc2.ni %0,$vi10\n\t" \
                      "vlqi $vf20,($vi10++)\n\t" \
                      "vnop\n\tvnop" : : "r"(slot)); \
} while (0)

static __inline__ void vu0SetBiasVf19(void)
{
    ee_qword bias;
    __asm__ volatile ("lui %0,0x4500\n\t"
                      "dsll32 %0,%0,0\n\t"
                      "pcpyld %0,%0,%0\n\t"
                      "qmtc2.ni %0,$vf19\n\t"
                      "vadd $vf19,$vf19,$vf22" : "=r"(bias));
}

/* Matrix upload, transform update, lighting upload, and VU0 stack initialization. */
#define EE_VU0_STORE_MATRIX_20_23(address) do { \
    __asm__ volatile ("sqc2 $vf20,0(%0)\n\t" \
                      "sqc2 $vf21,16(%0)\n\t" \
                      "sqc2 $vf22,32(%0)\n\t" \
                      "sqc2 $vf23,48(%0)" : : "r"(address) : "memory"); \
} while (0)

#define EE_VU0_STORE_MATRIX_24_27(address) do { \
    __asm__ volatile ("sqc2 $vf24,0(%0)\n\t" \
                      "sqc2 $vf25,16(%0)\n\t" \
                      "sqc2 $vf26,32(%0)\n\t" \
                      "sqc2 $vf27,48(%0)" : : "r"(address) : "memory"); \
} while (0)

static __inline__ void vu0LoadProjectionTo24(int slot)
{
    __asm__ volatile ("ctc2.ni %0,$10\n\t"
                      "vlqi $vf24,($vi10++)\n\t"
                      "vlqi $vf25,($vi10++)\n\t"
                      "vlqi $vf26,($vi10++)\n\t"
                      "vlqi $vf27,($vi10++)\n\t"
                      "vnop\n\tvnop" : : "r"(slot));
}

static __inline__ void vu0LoadModelviewTo1(int slot)
{
    __asm__ volatile ("ctc2.ni %0,$10\n\t"
                      "vlqi $vf1,($vi10++)\n\t"
                      "vlqi $vf2,($vi10++)\n\t"
                      "vlqi $vf3,($vi10++)\n\t"
                      "vlqi $vf4,($vi10++)" : : "r"(slot));
}

static __inline__ void vu0Move28To24(void)
{
    __asm__ volatile ("vmove $vf24,$vf28\n\t"
                      "vmove $vf25,$vf29\n\t"
                      "vmove $vf26,$vf30\n\t"
                      "vmove $vf27,$vf31");
}

static __inline__ void vu0Multiply24By28(void)
{
    __asm__ volatile (
        "vmulax ACC,$vf24,$vf28x\n\t"
        "vmadday ACC,$vf25,$vf28y\n\t"
        "vmaddaz ACC,$vf26,$vf28z\n\t"
        "vmaddw $vf1,$vf27,$vf28w\n\t"
        "vmulax ACC,$vf24,$vf29x\n\t"
        "vmadday ACC,$vf25,$vf29y\n\t"
        "vmaddaz ACC,$vf26,$vf29z\n\t"
        "vmaddw $vf2,$vf27,$vf29w\n\t"
        "vmulax ACC,$vf24,$vf30x\n\t"
        "vmadday ACC,$vf25,$vf30y\n\t"
        "vmaddaz ACC,$vf26,$vf30z\n\t"
        "vmaddw $vf3,$vf27,$vf30w\n\t"
        "vmulax ACC,$vf24,$vf31x\n\t"
        "vmadday ACC,$vf25,$vf31y\n\t"
        "vmaddaz ACC,$vf26,$vf31z\n\t"
        "vmaddw $vf27,$vf27,$vf31w\n\t"
        "vmulw $vf24,$vf1,$vf0w\n\t"
        "vmulw $vf25,$vf2,$vf0w\n\t"
        "vmulw $vf26,$vf3,$vf0w");
}

static __inline__ void vu0Multiply24By1(void)
{
    __asm__ volatile (
        "vmulax ACC,$vf24,$vf1x\n\t"
        "vmadday ACC,$vf25,$vf1y\n\t"
        "vmaddaz ACC,$vf26,$vf1z\n\t"
        "vmaddw $vf1,$vf27,$vf1w\n\t"
        "vmulax ACC,$vf24,$vf2x\n\t"
        "vmadday ACC,$vf25,$vf2y\n\t"
        "vmaddaz ACC,$vf26,$vf2z\n\t"
        "vmaddw $vf2,$vf27,$vf2w\n\t"
        "vmulax ACC,$vf24,$vf3x\n\t"
        "vmadday ACC,$vf25,$vf3y\n\t"
        "vmaddaz ACC,$vf26,$vf3z\n\t"
        "vmaddw $vf3,$vf27,$vf3w\n\t"
        "vmulax ACC,$vf24,$vf4x\n\t"
        "vmadday ACC,$vf25,$vf4y\n\t"
        "vmaddaz ACC,$vf26,$vf4z\n\t"
        "vmaddw $vf27,$vf27,$vf4w\n\t"
        "vmulw $vf24,$vf1,$vf0w\n\t"
        "vmulw $vf25,$vf2,$vf0w\n\t"
        "vmulw $vf26,$vf3,$vf0w");
}

static __inline__ void vu0StoreSlotViaVf1(int slot, unsigned int *destination)
{
    __asm__ volatile ("ctc2.ni %0,$10\n\t"
                      "vlqi $vf1,($vi10++)\n\t"
                      "vnop\n\tvnop\n\t"
                      "sqc2 $vf1,0(%1)" : : "r"(slot), "r"(destination) : "memory");
}

#define EE_VU0_LOAD_SCALE_VF10(value, hi, lo) \
    __asm__ volatile ("pcpyld %0,%1,%2\n\tvnop\n\tqmtc2 %0,$vf10" \
                      : "=r"(value) : "r"(hi), "r"(lo))

#define EE_VU0_LOAD_CLAMP_VF9(value, hi, lo) \
    __asm__ volatile ("pcpyld %0,%1,%2\n\tqmtc2 %0,$vf9" \
                      : "=r"(value) : "r"(hi), "r"(lo))

static __inline__ void vu0ScaleLitColorsByVf10(void)
{
    __asm__ volatile ("vmul.xyzw $vf4,$vf4,$vf10\n\t"
                      "vmul.xyzw $vf5,$vf5,$vf10\n\t"
                      "vmul.xyzw $vf6,$vf6,$vf10\n\t"
                      "vmul.xyzw $vf7,$vf7,$vf10\n\t"
                      "vmul.xyzw $vf8,$vf8,$vf10");
}

static __inline__ void vu0StoreVf1Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf1,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf2Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf2,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf3Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf3,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf4Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf4,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf5Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf5,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf6Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf7Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf7,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf8Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf8,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf9Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf9,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0StoreVf23Memory(unsigned int *destination)
{
    __asm__ volatile ("sqc2 $vf23,0(%0)" : : "r"(destination) : "memory");
}

static __inline__ void vu0ResetBothUnits(void)
{
    unsigned int fbrst;
    __asm__ volatile (
        "cfc2.ni %0, $vi28\n\t"
        "ori %0, %0, 0x202\n\t"
        "ctc2.ni %0, $vi28"
        : "=r"(fbrst));
}

#define EE_VU0_SET_MATRIX_STACKS(mvStack, projStack, texStack) \
    __asm__ volatile ("ctc2.ni %0,$vi11" : : "r"(mvStack)); \
    __asm__ volatile ("ctc2.ni %0,$vi12" : : "r"(projStack)); \
    __asm__ volatile ("ctc2.ni %0,$vi13" : : "r"(texStack))

#define EE_VU0_STORE_IDENTITY_SLOT(slot) \
    __asm__ volatile ("ctc2.ni %0,$vi10\n\t" \
                      "vsqi.xyzw $vf28,($vi10++)\n\t" \
                      "vsqi.xyzw $vf29,($vi10++)\n\t" \
                      "vsqi.xyzw $vf30,($vi10++)\n\t" \
                      "vsqi.xyzw $vf31,($vi10++)\n\t" \
                      "vnop\n\t" \
                      "vnop" : : "r"(slot))

#define EE_VU0_INIT_CLIP_CONSTANTS(limitsSlot, offsetSlot, clipScaleSlot, value) \
    __asm__ volatile ("li %0,0x7f7fffff\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "qmtc2.ni %0,$vf1\n\t" \
                      "li %0,%1\n\t" \
                      "ctc2.ni %0,$vi10\n\t" \
                      "vsqi.xyzw $vf1,($vi10++)\n\t" \
                      "li %0,0x437f0000\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "qmtc2.ni %0,$vf1\n\t" \
                      "li %0,%2\n\t" \
                      "ctc2.ni %0,$vi10\n\t" \
                      "vsqi.w $vf1,($vi10++)\n\t" \
                      "li %0,0x3f800000\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "qmtc2.ni %0,$vf1\n\t" \
                      "li %0,%3\n\t" \
                      "ctc2.ni %0,$vi10\n\t" \
                      "vsqi.xyzw $vf1,($vi10++)\n\t" \
                      : "=r"(value) \
                      : "i"(limitsSlot), "i"(offsetSlot), "i"(clipScaleSlot))

/* Particle field wrapping, screen/UV quad generation, and lens flare projection. */
static __inline__ float vu0PositiveRemainder(float offset, float span)
{
    ee_qword bits;
    float result;

    __asm__ volatile ("mfc1 %0,%1\n\t"
                      "qmtc2.ni %0,$vf2\n\t"
                      "vdiv Q,$vf0w,$vf2x"
                      : "=r"(bits) : "f"(span));
    __asm__ volatile ("mfc1 %0,%1\n\t"
                      "qmtc2.ni %0,$vf1\n\t"
                      "vwaitq\n\t"
                      "vmulq $vf3,$vf1,Q\n\t"
                      "vftoi0 $vf3,$vf3\n\t"
                      "vitof0 $vf3,$vf3\n\t"
                      "vmul $vf3,$vf3,$vf2\n\t"
                      "vsub $vf3,$vf1,$vf3"
                      : "=r"(bits) : "f"(offset));
    if (offset < 0.0f)
        __asm__ volatile ("vadd $vf3,$vf3,$vf2");
    __asm__ volatile ("qmfc2.ni %0,$vf3\n\t"
                      "mtc1 %0,%1" : "=r"(bits), "=f"(result));
    return result;
}

#define EE_VU0_CLIP_POINT_VF1(x, y, z, xBits, yBits, point, scratch) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(xBits) : "f"(x)); \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(yBits) : "f"(y)); \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(point) : "f"(z)); \
    (scratch) = 0x3f800000; \
    __asm__ volatile ("pextlw %0,%0,%2\n\t" \
                      "pextlw %1,%1,%3\n\t" \
                      "pextlw %0,%1,%0\n\t" \
                      "qmtc2.ni %0,$vf1\n\t" \
                      "vmulax ACC,$vf24,$vf1x\n\t" \
                      "vmadday ACC,$vf25,$vf1y\n\t" \
                      "vmaddaz ACC,$vf26,$vf1z\n\t" \
                      "vmaddw $vf1,$vf27,$vf0w\n\t" \
                      "vclipw $vf1,$vf1w\n\t" \
                      "vnop\n\tvnop\n\tvnop\n\tvnop\n\t" \
                      "cfc2.ni %1,$18" \
                      : "+&r"(point), "+&r"(scratch) \
                      : "r"(xBits), "r"(yBits))

#define EE_VU0_PROJECT_PARTICLE_VF1(scaleSlot, offsetSlot) \
    __asm__ volatile ("ctc2.ni %0,$10\n\t" \
                      "vlqi $vf3,($vi10++)\n\t" \
                      "vnop\n\tvnop" : : "r"(scaleSlot)); \
    __asm__ volatile ("ctc2.ni %0,$10\n\t" \
                      "vlqi $vf4,($vi10++)\n\t" \
                      "vnop\n\tvnop" : : "r"(offsetSlot)); \
    __asm__ volatile ("vdiv Q,$vf0w,$vf1w\n\t" \
                      "vmini $vf1,$vf1,$vf21\n\t" \
                      "vwaitq\n\t" \
                      "vmulq $vf1,$vf1,Q\n\t" \
                      "vmulaw ACC,$vf22,$vf0w\n\t" \
                      "vmadd $vf1,$vf1,$vf23")

#define EE_VU0_PARTICLE_SCREEN_BOUNDS() \
    __asm__ volatile ("vsub.x $vf2,$vf4,$vf3\n\t" \
                      "vadd.y $vf2,$vf4,$vf3")

#define EE_VU0_LOAD_VF5_XY(dx, dy, xOffset, offset) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(xOffset) : "f"(dx)); \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(offset) : "f"(dy)); \
    __asm__ volatile ("pextlw %0,%0,%1" : "+r"(offset) : "r"(xOffset)); \
    __asm__ volatile ("qmtc2.ni %0,$vf5" : : "r"(offset))

#define EE_VU0_LOAD_VF5_Y_REUSE_X(dy, xOffset, offset) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(offset) : "f"(dy)); \
    __asm__ volatile ("pextlw %0,%0,%1" : "+r"(offset) : "r"(xOffset)); \
    __asm__ volatile ("qmtc2.ni %0,$vf5" : : "r"(offset))

#define EE_VU0_LOAD_VF5_X_ZERO_Y(dx, offset) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(offset) : "f"(dx)); \
    __asm__ volatile ("pextlw %0,$0,%0" : "+r"(offset)); \
    __asm__ volatile ("qmtc2.ni %0,$vf5" : : "r"(offset))

#define EE_VU0_LOAD_VF5_X_ONLY(dx, offset) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(offset) : "f"(dx)); \
    __asm__ volatile ("qmtc2.ni %0,$vf5" : : "r"(offset))

#define EE_VU0_STORE_VF1_PLUS_VF5_FIXED4(destination) \
    __asm__ volatile ("vadd $vf6,$vf1,$vf5\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_XY_VF2(destination) \
    __asm__ volatile ("vsub $vf6,$vf1,$vf5\n\t" \
                      "vmax.xy $vf6,$vf6,$vf2\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_STORE_VF1_PLUS_VF5_CLAMP_Y_VF2X(destination) \
    __asm__ volatile ("vadd $vf6,$vf1,$vf5\n\t" \
                      "vmaxx.y $vf6,$vf6,$vf2x\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_X_VF2(destination) \
    __asm__ volatile ("vsub $vf6,$vf1,$vf5\n\t" \
                      "vmax.x $vf6,$vf6,$vf2\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_PARTICLE_SHIFT_TO_UV() \
    __asm__ volatile ("vsub $vf1,$vf1,$vf4\n\t" \
                      "vadd.x $vf1,$vf1,$vf3\n\t" \
                      "vsub.y $vf1,$vf1,$vf3")

#define EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_XY_ZERO(destination) \
    __asm__ volatile ("vsub $vf6,$vf1,$vf5\n\t" \
                      "vmaxx.xy $vf6,$vf6,$vf0x\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_STORE_VF1_PLUS_VF5_CLAMP_Y_ZERO(destination) \
    __asm__ volatile ("vadd $vf6,$vf1,$vf5\n\t" \
                      "vmaxx.y $vf6,$vf6,$vf0x\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_X_ZERO(destination) \
    __asm__ volatile ("vsub $vf6,$vf1,$vf5\n\t" \
                      "vmaxx.x $vf6,$vf6,$vf0x\n\t" \
                      "vftoi4 $vf6,$vf6" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf6,0(%0)" : : "r"(destination) : "memory")

#define EE_VU0_LOAD_PROJECTION_SCALE_X(slot, row, scale) \
    __asm__ volatile ("ctc2.ni %2,$10\n\t" \
                      "vlqi $vf24,($vi10++)\n\t" \
                      "vlqi $vf25,($vi10++)\n\t" \
                      "vlqi $vf26,($vi10++)\n\t" \
                      "vlqi $vf27,($vi10++)\n\t" \
                      "vnop\n\tvnop\n\t" \
                      "qmfc2.ni %0,$vf24\n\t" \
                      "mtc1 %0,%1" : "=&r"(row), "=f"(scale) : "r"(slot))

#define EE_VU0_PROJECT_FLARE_VF5(x, y, z, xBits, yBits, point, scratch, dstPos, outClip) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(xBits) : "f"(x)); \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(yBits) : "f"(y)); \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(point) : "f"(z)); \
    (scratch) = 0x3f800000; \
    __asm__ volatile ("pextlw %0,%0,%2\n\t" \
                      "pextlw %1,%1,%3\n\t" \
                      "pextlw %0,%1,%0\n\t" \
                      "qmtc2.ni %0,$vf5\n\t" \
                      "vmulax ACC,$vf24,$vf5x\n\t" \
                      "vmadday ACC,$vf25,$vf5y\n\t" \
                      "vmaddaz ACC,$vf26,$vf5z\n\t" \
                      "vmaddw $vf5,$vf27,$vf0w" \
                      : "+&r"(point), "+&r"(scratch) \
                      : "r"(xBits), "r"(yBits)); \
    __asm__ volatile ("pextlw %0,$0,%0\n\t" \
                      "pextlw %0,%0,%0\n\t" \
                      "qmtc2.ni %0,$vf7\n\t" \
                      "vmove $vf12,$vf5\n\t" \
                      "vmul.xy $vf12,$vf12,$vf7\n\t" \
                      "vclipw $vf12,$vf12w\n\t" \
                      "vnop\n\tvnop\n\tvnop\n\tvnop\n\t" \
                      "cfc2.ni %0,$18" : "=r"(scratch) : "0"(0x3f400000)); \
    (outClip) = (scratch) & 0x3f; \
    __asm__ volatile ("vdiv Q,$vf0w,$vf5w\n\t" \
                      "vmini $vf5,$vf5,$vf21\n\t" \
                      "vwaitq\n\t" \
                      "vmulq $vf5,$vf5,Q\n\t" \
                      "vmulaw ACC,$vf22,$vf0w\n\t" \
                      "vmadd $vf5,$vf5,$vf23\n\t" \
                      "sqc2 $vf5,0(%0)" : : "r"(dstPos) : "memory")

#define EE_VU0_FLARE_MASK_INIT(radius, bits, rimDst, centerDst) \
    __asm__ volatile ("mfc1 %0,%1" : "=r"(bits) : "f"(radius)); \
    __asm__ volatile ("qmtc2.ni %0,$vf7" : : "r"(bits)); \
    __asm__ volatile ("vsub.yzw $vf7,$vf0,$vf0\n\t" \
                      "vmul $vf12,$vf7,$vf11\n\t" \
                      "vadd $vf12,$vf5,$vf12\n\t" \
                      "vftoi4 $vf12,$vf12"); \
    __asm__ volatile ("sqc2 $vf12,0(%0)" : : "r"(rimDst) : "memory"); \
    __asm__ volatile ("vftoi4 $vf12,$vf5" : : : "memory"); \
    __asm__ volatile ("sqc2 $vf12,0(%0)" : : "r"(centerDst) : "memory")

#define EE_VU0_FLARE_MASK_STEP(destination) \
    __asm__ volatile ("vmul $vf12,$vf7,$vf11\n\t" \
                      "vadd $vf12,$vf5,$vf12\n\t" \
                      "vftoi4 $vf12,$vf12\n\t" \
                      "sqc2 $vf12,0(%0)\n\t" \
                      "vmulax ACC,$vf9,$vf7x\n\t" \
                      "vmaddy $vf7,$vf10,$vf7y" : : "r"(destination) : "memory")

/* Copies the active VU0 matrix (vf28..vf31) into scratch registers vf20..vf23. */
#define EE_VU0_COPY_MATRIX_TO_VF20() do { \
    __asm__ volatile ("vmove $vf20, $vf28"); \
    __asm__ volatile ("vmove $vf21, $vf29"); \
    __asm__ volatile ("vmove $vf22, $vf30"); \
    __asm__ volatile ("vmove $vf23, $vf31"); \
} while (0)

/* Loads a 4x4 matrix from a VU0 data-memory slot into scratch registers vf20..vf23. */
#define EE_VU0_LOAD_MATRIX_SLOT_TO_VF20(slot) { \
    __asm__ volatile ("ctc2 %0, $vi10" : : "r"(slot)); \
    __asm__ volatile ("vlqi $vf20, ($vi10++)"); \
    __asm__ volatile ("vlqi $vf21, ($vi10++)"); \
    __asm__ volatile ("vlqi $vf22, ($vi10++)"); \
    __asm__ volatile ("vlqi $vf23, ($vi10++)"); \
    __asm__ volatile ("vnop"); \
    __asm__ volatile ("vnop"); \
}

#endif
