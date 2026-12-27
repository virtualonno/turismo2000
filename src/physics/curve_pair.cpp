/* Piecewise-linear paired curve helpers. */
#include "fixed_point.h"

/* Interpolate two result curves over the first curve's ordered key table. */
extern "C" int interpolateCurvePair(const CurveShort *first, const CurveShort *second, short x,
                                    short *firstY, short *secondY)
{
    short *keys = first->x;
    short *a = first->y;
    short *b = second->y;
    unsigned short last = first->count - 1;
    if (x <= keys[0]) {
        *firstY = a[0];
        *secondY = b[0];
        return 1;
    }
    if (x >= keys[last]) {
        *firstY = a[last];
        *secondY = b[last];
        return 1;
    }
    unsigned short i;
    for (i = 1; i < last && x >= keys[i]; ++i) {}
    int offset = x - keys[i - 1];
    int width = keys[i] - keys[i - 1];
    int startA = a[i - 1];
    *firstY = startA + offset * (a[i] - startA) / width;
    int startB = b[i - 1];
    *secondY = startB + offset * (b[i] - startB) / width;
    return 1;
}
