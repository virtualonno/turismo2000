/* Q12 orientation-axis and signed-angle helpers for the vehicle simulation. */
#include "fixed_point.h"

/* Every product and sum of two products rounds towards zero once. */
/* Build forward, right, and up body axes from heading, roll, and pitch angles. */
extern "C" void buildOrientationAxesQ12(short *forward, short *right, short *up,
                                        int pitch, int roll, int heading)
{
    int sh = g_sineTable[heading & 4095];
    int ch = g_cosineTable[heading & 4095];
    int sr = g_sineTable[roll & 4095];
    int cr = g_cosineTable[roll & 4095];
    int sp = g_sineTable[pitch & 4095];
    int cp = g_cosineTable[pitch & 4095];

    int x = mulShift<12>(ch, sr);
    int y = mulShift<12>(sh, sr);

    right[0] = mulShift<12>(ch, cr);
    right[1] = mulShift<12>(sh, cr);
    right[2] = -sr;

    forward[0] = dotQ12(x, sp, -sh, cp);
    forward[1] = dotQ12(y, sp, ch, cp);
    forward[2] = mulShift<12>(cr, sp);

    up[0] = dotQ12(x, cp, sh, sp);
    up[1] = dotQ12(y, cp, -ch, sp);
    up[2] = mulShift<12>(cr, cp);
}

/* Normalize an angle to the signed half-turn interval. */
extern "C" int wrapSignedAngle(int angle)
{
    if (angle < -2048) {
        while (angle < -2048) {
            angle += 4096;
        }
    } else {
        while (angle >= 2048) {
            angle -= 4096;
        }
    }
    return angle;
}

/* Return the shortest signed difference between two turn angles. */
extern "C" int getAngleDifference(int a, int b)
{
    int d = wrapSignedAngle(a) - wrapSignedAngle(b);

    if (d >= 2048) {
        d -= 4096;
    } else if (d < -2048) {
        d += 4096;
    }
    return d;
}
