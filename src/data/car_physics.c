/* What the air, the ground and the walls do to a car. loadEnvironmentSettings makes all the
 * other values from the settings.
 * Section: .data (0x0028E108..0x0028E1D4, 204 bytes)
 */
#include "environment.h"

struct EnvironmentTables {
    int resistanceSpeeds[8], resistanceFactors[8];
    struct CurveInt resistanceCurve;
    int unused76;                       /* aligns surfaceResistanceScale to 8 B without padding size to 208 */
    int surfaceResistanceScale[8];
    short surfaceWaveAmplitude[8], surfaceWaveFrequency[8];
    struct EnvironmentSettings settings;
};

struct EnvironmentTables g_environmentTables __attribute__((section(".data"), aligned(8))) = {
    { 0, 4552, 22760, 66004, 132008, 227600, 350504, 455200 },
    { 0, 0, 41, 61, 131, 295, 590, 1044 },
    { 8, g_resistanceSpeeds, g_resistanceFactors },
    0,
    { 409, 819, 52428, 104448, 6144, 4096, 52428, 409 },
    { 0, 0, 253, 512, 40, 20, 0, 0 },
    { 512, 512, 2048, 5120, 5120, 2048, 1024, 512 },
    {
        .airDensity = 8, .slipstreamDensity = 2, .wallFullSpeed = 120, .wallSpeedRetention = 60,
        .wallFullSpeedAlternate = 60, .wallSpeedRetentionAlternate = 30, .resistancePointCount = 8,
        .resistanceSpeeds = { 0, 2, 10, 29, 58, 100, 154, 200 },
        .resistanceFactors = { 0, 0, 10, 15, 32, 72, 144, 255 },
        .waveAmplitudes = { 0, 0, 62, 50, 50, 5, 0, 0 },
        .resistanceScales = { 1, 2, 128, 255, 15, 10, 128, 1 },
        .waveFrequencies = { 20, 20, 80, 200, 200, 80, 40, 20 },
        .waveScaleFlags = { 0, 0, 1, 1, 1, 1, 1, 1 }
    }
};

__asm__(".globl g_resistanceSpeeds\ng_resistanceSpeeds = g_environmentTables + 0\n");
__asm__(".globl g_resistanceFactors\ng_resistanceFactors = g_environmentTables + 32\n");
__asm__(".globl g_resistanceCurve\ng_resistanceCurve = g_environmentTables + 64\n");
__asm__(".globl g_surfaceResistanceScale\ng_surfaceResistanceScale = g_environmentTables + 80\n");
__asm__(".globl g_surfaceWaveAmplitude\ng_surfaceWaveAmplitude = g_environmentTables + 112\n");
__asm__(".globl g_surfaceWaveFrequency\ng_surfaceWaveFrequency = g_environmentTables + 128\n");
__asm__(".globl g_environmentSettings\ng_environmentSettings = g_environmentTables + 144\n");
