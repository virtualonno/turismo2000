/* The names of the course lines for the messages at their loading.
 * Section: .data (0x0028E880..0x0028E89C, 28 bytes)
 */

extern "C" {
extern const char g_standardLineName[];
extern const char g_emergencyLineName[];
extern const char g_rightLineName[];
extern const char g_leftLineName[];
extern const char g_pitInLineName[];
extern const char g_pitStopLineName[];
extern const char g_attackLineName[];

const char *g_courseLineNames[7] = {
    g_standardLineName, g_rightLineName, g_leftLineName, g_pitInLineName,
    g_pitStopLineName, g_emergencyLineName, g_attackLineName
};
}
