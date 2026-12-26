/* The input of a replay that has no more recorded frames.
 * Section: .data (0x0026C268..0x0026C274, 12 bytes)
 */

#include "race_input.h"

struct DriverInput g_emptyRaceInputRecord
    __attribute__((section(".data"), aligned(8))) = { 0 };
