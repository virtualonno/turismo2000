/* The spacing of adjustable gears, for gearboxes with 5, 6 and 7 of them.
 * Section: .data (0x0028F000..0x0028F012, 18 bytes)
 */
#include "car_spec.h"

struct GearSpacing g_gearSpacings[3] __attribute__((aligned(4))) = {
    { { 155, 165 }, { 188, 190 }, { 190, 200 } },
    { { 165, 175 }, { 190, 192 }, { 190, 200 } },
    { { 170, 180 }, { 192, 194 }, { 190, 200 } }
};
