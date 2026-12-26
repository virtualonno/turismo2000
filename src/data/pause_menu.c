/* What the pause menu draws: a dark quad over the race and its lines.
 * Section: .data (0x0026C708..0x0026C76C, 100 bytes)
 */

extern const char g_emptyPauseLabel[];
extern const char g_continueLabel[];
extern const char g_exitLabel[];

int g_pausePadding[2] = { 0, 0 };
float g_pauseBackdropVertices[4][3] = {
    { -1.0f, 1.0f, 0.0f },
    { 1.0f, 1.0f, 0.0f },
    { -1.0f, -1.0f, 0.0f },
    { 1.0f, -1.0f, 0.0f }
};
unsigned int g_pauseBackdropColors[4] = { 0x50000000, 0x50000000, 0x50000000, 0x50000000 };
short g_pauseLinePositions[4][2] = { { 0, 0 }, { 52, 28 }, { 74, 52 }, { 0, 0 } };
const char *g_pauseLineTexts[3] = { g_emptyPauseLabel, g_continueLabel, g_exitLabel };
