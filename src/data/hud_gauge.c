/* How the computer drives, for each CarGripGroup and for dirt.
 * Section: .data (0x0028F188..0x0028F1D8, 80 bytes)
 */
#include "car_spec.h"

struct AiDriverSpec g_aiDriverSpecs[5] __attribute__((aligned(4))) = {
    {
        .braking = 100, .speed = 100, .speedBias = 100, .steeringGain = 120, .throttleGain = 100,
        .lookaheadSpeed = 90, .minimumLookahead = 15, .maximumLookahead = 50, .stabilityGain = 20,
        .stabilityThreshold = 10, .tractionScale = 20, .tractionThreshold = 75,
        .tractionGain = 40, .frontGripShare = 100
    },
    {
        .braking = 100, .speed = 105, .speedBias = 100, .steeringGain = 170, .throttleGain = 50,
        .lookaheadSpeed = 90, .minimumLookahead = 17, .maximumLookahead = 45, .stabilityGain = 20,
        .stabilityThreshold = 10, .tractionScale = 20, .tractionThreshold = 75,
        .tractionGain = 40, .frontGripShare = 100
    },
    {
        .braking = 100, .speed = 100, .speedBias = 100, .steeringGain = 120, .throttleGain = 100,
        .lookaheadSpeed = 90, .minimumLookahead = 15, .maximumLookahead = 50, .stabilityGain = 20,
        .stabilityThreshold = 10, .tractionScale = 20, .tractionThreshold = 75,
        .tractionGain = 40, .frontGripShare = 70
    },
    {
        .braking = 100, .speed = 100, .speedBias = 100, .steeringGain = 120, .throttleGain = 50,
        .lookaheadSpeed = 90, .minimumLookahead = 15, .maximumLookahead = 50, .stabilityGain = 20,
        .stabilityThreshold = 10, .tractionScale = 20, .tractionThreshold = 75,
        .tractionGain = 40, .frontGripShare = 70
    },
    {
        .braking = 100, .speed = 100, .speedBias = 105, .steeringGain = 100, .throttleGain = 50,
        .lookaheadSpeed = 90, .minimumLookahead = 20, .maximumLookahead = 40, .stabilityGain = 20,
        .stabilityThreshold = 30, .tractionScale = 20, .tractionThreshold = 50,
        .tractionGain = 40, .frontGripShare = 50
    }
};
