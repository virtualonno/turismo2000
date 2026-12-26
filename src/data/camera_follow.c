/* How loud the tires skid and how much smoke or dust they raise.
 * Section: .data (0x0028EB50..0x0028EB78, 40 bytes)
 */
#include "tire_feedback.h"

struct TireFeedback g_tireFeedbackTable __attribute__((aligned(4))) = {
    .skidScale = 50, .skidCap = 255,
    .skidBrake = 80, .skidDrive = 255, .skidSlipCap = 255, .skidBias = 55,
    .skidMax = 255, .skidMin = 60,
    .skidSpeed = 50,
    .angleScale = { 20, 10 }, .angleCap = { 50, 255 },
    .dustBrake = { 35, 80 }, .dustDrive = { 100, 255 },
    .dustSlipCap = { 255, 140 }, .dustBias = { 120, 120 },
    .dustMax = { 130, 140 }, .dustMin = { 1, 0 },
    .interval = { 10, 1 },
    .dustSpeed = 10, .dustSpeedCap = 255
};
