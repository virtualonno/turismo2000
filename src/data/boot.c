/* The two buffers for display lists, which their constructor fills in at the start.
 * Section: .data (0x002667A8..0x002667B8, 16 bytes)
 */

#include "pgl.h"

struct DmaPacketBuffers g_dmaPacketBuffers
    __attribute__((section(".data"), aligned(8))) = { { 0, 0 }, 0, 0 };
