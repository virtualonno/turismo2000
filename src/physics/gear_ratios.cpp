#include "car_setup.h"

/* Spreads gear ratios (in thousandths) so top gear reaches topSpeed km/h at
   peak engine speed. */
extern "C" void calculateGearRatios(CarSpec *spec, int topSpeed, short *ratios)
{
    unsigned char driveType, drivenAxle;
    short torqueSplit, couplingLimit, radius, width, height;
    resolveDrivetrainSettings(spec, &driveType, &drivenAxle, &torqueSplit, &couplingLimit);
    calculateTireDimensions(spec, drivenAxle, &radius, &width, &height);
    int gears = spec->gearCount;
    int i = gears;
    if (i < 5)
        i = 5;
    GearSpacing *spacings = g_gearSpacings;
    spacings -= 5;
    GearSpacing *spacing = &spacings[i];
    int speed = topSpeed * KMH;
    int t = ((topSpeed - 150) << 12) / (400 - 150);
    int finalRatio = (spec->finalDriveRatio << 12) / 1000;
    int circumference = (radius * TWO_PI >> 12) * 100;
    int ratio = fixedDivQ12(spec->maximumRpm * circumference, speed);
    ratio = fixedDivQ12(ratio / 60, finalRatio);
    int base = (200 << 12) / spacing->step[1];
    int step = base + fixedMulQ12(t, (200 << 12) / spacing->step[0] - base);
    base = (200 << 12) / spacing->change[1];
    int change = base + fixedMulQ12(t, (200 << 12) / spacing->change[0] - base);
    base = (200 << 12) / spacing->first[1];
    int first = base + fixedMulQ12(t, (200 << 12) / spacing->first[0] - base);
    for (i = gears; i > 0; --i) {
        if (i == 1)
            ratio = fixedMulQ12(ratio, first);
        ratios[i] = fixedMulQ12(ratio, 1000);
        ratio = fixedMulQ12(ratio, step);
        step = fixedMulQ12(step, change);
    }
    int reverse = (ratios[1] * 3 + ratios[2]) / 4;
    ratios[0] = reverse;
}

/* How far a player may move each ratio: towards its neighbours, a third of the way. */
void calculateGearRatioBounds(int gears, const short *ratios, short *lower, short *upper)
{
    upper[1] = ratios[1] * 9 / 8;
    for (int i = 1; i < gears; i++) {
        lower[i] = (ratios[i] * 2 + ratios[i + 1]) / 3;
        upper[i + 1] = (ratios[i] + ratios[i + 1] * 2) / 3;
    }
    lower[gears] = ratios[gears] * 7 / 8;
    lower[0] = ratios[0] * 7 / 8;
    upper[0] = ratios[0] * 9 / 8;
}

/* Gear spacing ratios at 400 and 150 km/h for 5-, 6-, and 7-speed gearboxes. */
struct GearSpacing g_gearSpacings[3] __attribute__((aligned(4))) = {
    { { 155, 165 }, { 188, 190 }, { 190, 200 } },
    { { 165, 175 }, { 190, 192 }, { 190, 200 } },
    { { 170, 180 }, { 192, 194 }, { 190, 200 } }
};
