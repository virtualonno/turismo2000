#ifndef FIXED_POINT_H
#define FIXED_POINT_H

/* Fixed-point arithmetic of the simulation. Numbers have 12 fraction bits (Q12) unless
   a name or a comment says otherwise, and a turn has 4096 angle units. */

#define DEGREES(n) ((n) * 4096 / 360)

/* A curve through points in rising order of x, constant beyond its ends. */
struct CurveShort {
    short count;
    short *x, *y;
};

struct CurveInt {
    short count;
    int *x, *y;
};

#ifdef __cplusplus

enum { KMH = 1138 };                /* 1 km/h in metres per second, Q12 */

/* A product with SHIFT more fraction bits than the result, rounded towards zero. */
template <int SHIFT> static inline int mulShift(int a, int b)
{
    int bias = a ^ b;
    int product = a * b;
    bias = (bias >> 31) & ((1 << SHIFT) - 1);
    return (product + bias) >> SHIFT;
}

/* The same for products of more than 32 bits. */
template <int SHIFT> static inline int mulShiftWide(int a, int b)
{
    int bias = a ^ b;
    long product = (long)a * b;
    const int mask = (1 << SHIFT) - 1;
    bias = (bias >> 31) & mask;
    int fraction = product & mask;
    int whole = product >> SHIFT;
    return whole + ((fraction + bias) >> SHIFT);
}

/* The product of two Q12 numbers, rounded down. */
static inline int mulQ12Floor(int a, int b)
{
    return ((long)a * b) >> 12;
}

/* a * b + c * d, rounded once towards zero. */
static inline int dotQ12(int a, int b, int c, int d)
{
    int sum = a * b + c * d;
    if (sum < 0)
        sum += 4095;
    return sum >> 12;
}

int fixedMulQ12(int a, int b);
int fixedMulQ12Shift(int a, int b, int shift);
int fixedDivQ12(int a, int b);
int fixedDivQ12Shift(int a, int b, int shift);
int fixedSumProductsQ12(int a, int b, int c, int d);
int fixedSumProductsQ12Shift(int a, int b, int c, int d, int shift);

extern "C" {
/* The axes of a body turned by the three angles. */
void buildOrientationAxesQ12(short *forward, short *right, short *up,
                             int pitch, int roll, int heading);
int wrapSignedAngle(int angle);     /* to less than half a turn */
int getAngleDifference(int a, int b);
int approximateDistance2D(int dx, int dy);
int approximateDistance3D(int x, int y, int z);

int interpolateIntCurve(const CurveInt *curve, int value);
short interpolateCurve(const CurveShort *curve, short value);
/* Two curves over the x of the first one. */
int interpolateCurvePair(const CurveShort *first, const CurveShort *second, short x,
                         short *firstY, short *secondY);

float sqrtf(float x);
float atan2f(float y, float x);
float sinf(float x);
float cosf(float x);
}

extern short g_sineTable[4096], g_cosineTable[4096];

static inline short sineQ12(short angle) { return g_sineTable[angle & 4095]; }
static inline short cosineQ12(short angle) { return g_cosineTable[angle & 4095]; }

#define RADIANS_TO_ANGLE(radians) ((int)((radians) * 2048.0f / 3.14159265f))
/* The direction of a vector with 12 fraction bits, in angle units. The second form is for the
   units that have a pi of its own for each use, see literals.h. */
#define ATAN2_Q12(y, x) RADIANS_TO_ANGLE(atan2f((y) / 4096.0f, (x) / 4096.0f))
#define ATAN2_Q12_BY_PI(y, x, pi) \
    ((int)(atan2f((y) / 4096.0f, (x) / 4096.0f) * 2048.0f / (pi)))

#endif

#endif
