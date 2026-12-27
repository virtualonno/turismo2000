/* Signed-short fixed-point curve lookup helper. */
#include "fixed_point.h"

/* Interpolate a signed-short curve, clamping outside its key range. */
extern "C" short interpolateCurve(const CurveShort *curve, short value)
{
    unsigned short last = curve->count - 1;
    short *y = curve->y;
    short *x = curve->x;
    int x0 = x[0];
    int x1 = x[last];
    if (value <= x0)
        return y[0];
    if (value >= x1)
        return y[last];

    unsigned short i;
    for (i = 1; i < last; ++i)
        if (value < x[i])
            break;

    x0 = x[i - 1];
    x1 = x[i];
    int y0 = y[i - 1];
    int y1 = y[i];
    return y0 + (value - x0) * (y1 - y0) / (x1 - x0);
}
