/* Integer fixed-point curve lookup helpers. */
#include "fixed_point.h"

/* Interpolate an integer curve with endpoint clamping and a wide product. */
extern "C" int interpolateIntCurve(const CurveInt *curve, int value)
{
    unsigned short hi = curve->count - 1;
    int *x = curve->x;
    int *y = curve->y;
    int first = x[0];
    int last = x[hi];
    if (value <= first)
        return y[0];
    if (value >= last)
        return y[hi];

    unsigned short lo = 0;
    unsigned short i;
    while (hi - lo > 3) {
        i = (hi + lo) / 2;
        int key = x[i];
        if (value < key)
            hi = i;
        else if (value != key)
            lo = i;
        else
            return y[i];
    }

    for (i = lo; i < hi; ++i)
        if (value < x[i])
            break;

    first = x[i - 1];
    last = x[i];
    int lowerY = y[i - 1];
    int upperY = y[i];
    long product = (long)(upperY - lowerY) * (value - first);
    return lowerY + (int)(product / (last - first));
}
