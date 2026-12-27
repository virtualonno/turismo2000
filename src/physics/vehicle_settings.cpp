#include "car_setup.h"

/* Converts the AI driver parameter row for gripGroup into Q12/Q16 fixed-point settings. */
void loadAiDriverSettings(AiDriverSettings *settings, int gripGroup)
{
    const AiDriverSpec *spec = &g_aiDriverSpecs[gripGroup];
    settings->steeringGain = (spec->steeringGain << 12) / 100;
    settings->minimumLookahead = spec->minimumLookahead << 16;
    settings->maximumLookahead = spec->maximumLookahead << 16;
    settings->lookaheadScale = fixedDivQ12(4096, spec->lookaheadSpeed * (2 * KMH));
    settings->unused38 = 4096;
    settings->brakingScale = (100 << 12) / spec->braking;
    settings->speedScale = (spec->speed << 12) / 100;
    settings->speedBias = (spec->speedBias - 100) * KMH;
    settings->throttleGain = (spec->throttleGain << 12) / 100;
    settings->brakeGain = (spec->brakeGain << 12) / 100;
    settings->frontGripShare = (spec->frontGripShare << 12) / 100;
    settings->stabilityGain = (spec->stabilityGain << 12) / 100;
    settings->stabilityThreshold = (spec->stabilityThreshold << 12) / 100;
    settings->tractionScale = (spec->tractionScale << 12) / 10;
    settings->tractionThreshold = (spec->tractionThreshold << 12) / 100;
    settings->tractionGain = (spec->tractionGain << 12) / 10;
}

/* Applies per-race AI braking and speed adjustments from RaceSettings. */
void applyAiDriverSettings(AiDriverSettings *settings, int gripGroup, const RaceSettings *race)
{
    int percent = 100;
    settings->unused38 = (percent << 12) / 100;
    int braking = race->aiBraking[gripGroup];
    if (!braking)
        braking = 100;
    if (braking > 100)
        braking = 100;
    settings->brakingScale = settings->brakingScale * 100 / braking;
    int speed = race->aiSpeeds[gripGroup];
    if (!speed)
        speed = 100;
    if (!race->aiSpeedsAdd) {
        settings->speedScale = settings->speedScale * speed / 100;
        settings->speedBias = settings->speedBias * speed / 100;
    } else {
        settings->speedBias += (speed - 100) * KMH;
    }
}

/* AI driver parameters per CarGripGroup (rows 0-3) plus a dirt preset (row 4). */
struct AiDriverSpec g_aiDriverSpecs[5] __attribute__((aligned(4))) = {
    { 100, 100, 100, 120, 100, 0, 90, 15, 50, 20, 10, 20, 75, 40, 100, 0 },
    { 100, 105, 100, 170,  50, 0, 90, 17, 45, 20, 10, 20, 75, 40, 100, 0 },
    { 100, 100, 100, 120, 100, 0, 90, 15, 50, 20, 10, 20, 75, 40,  70, 0 },
    { 100, 100, 100, 120,  50, 0, 90, 15, 50, 20, 10, 20, 75, 40,  70, 0 },
    { 100, 100, 105, 100,  50, 0, 90, 20, 40, 20, 30, 20, 50, 40,  50, 0 }
};
