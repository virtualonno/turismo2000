/* How far a computer driver turns the wheel, over its share of the largest angle, and how
 * much it moves the pedals in a frame. The numbers have 12 fraction bits.
 * Section: .data (0x0028F318..0x0028F364, 76 bytes)
 */
#include "fixed_point.h"

short g_steeringCurveInput[12] = { 0, 512, 1024, 1536, 2048, 2560, 3072, 3584, 4096, 0, 0, 0 };
short g_steeringCurveOutput[12] = { 0, 1720, 2600, 3160, 3510, 3730, 3880, 3980, 4096, 0, 0, 0 };
struct CurveShort g_steeringCurve = { 9, g_steeringCurveInput, g_steeringCurveOutput };
int g_steeringCurvePadding = 0;

/* Rise and fall of the throttle, of the brake and of the handbrake. A pedal needs a tenth of a
   second for its whole way; the handbrake is there at once. */
short g_pedalRates[6] = { 682, 682, 682, 682, 4096, 4096 };
