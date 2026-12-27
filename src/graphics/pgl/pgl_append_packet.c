/* DMA CNT packet reservation in the active PGL display-list buffer. */
#include "pgl_context.h"

struct PglPacket *pglAppendPacket(int qwc)
{
    struct PglPacket *tag = gPglContext.packet;
    struct PglPacket *packet;

    /* Zero length queries the payload address without consuming a tag. */
    if (qwc) {
        tag->data = PGL_DMA_CNT | qwc;
        gPglContext.packet = tag + (qwc + 1);
        tag->reg = 0;
    }
    packet = tag + 1;
    if (gPglContext.packetEnd < gPglContext.packet)
        PGL_ERROR("pglAppendPacket", "DMA buffer exhausted");
    return packet;
}
