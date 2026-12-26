/* For each course line, the lines to try in its place, where 0 is always there. A first
 * entry of -1 stands for the standard line.
 * Section: .data (0x0028E8B8..0x0028E8DB, 35 bytes)
 */

signed char g_courseLineFallbackOrder[7][5] __attribute__((aligned(8))) = {
    { -1, -1, -1, -1, 0 },
    { 1, 6, 2, 3, 0 },
    { 2, 6, 1, 3, 0 },
    { 3, 6, 1, 2, 0 },
    { 4, -1, -1, -1, 0 },
    { -1, -1, -1, -1, 0 },
    { 6, 0, 1, 2, 3 }
};
