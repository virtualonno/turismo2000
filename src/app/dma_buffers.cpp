#include "pgl.h"

static unsigned char g_bootDmaPacketBufferA[0x200000] __attribute__((aligned(64)));
static unsigned char g_bootDmaPacketBufferB[0x200000] __attribute__((aligned(64)));

DmaPacketBuffers::DmaPacketBuffers()
{
    buffers[0] = (struct PglPacket *)g_bootDmaPacketBufferA;
    buffers[1] = (struct PglPacket *)g_bootDmaPacketBufferB;
    size = sizeof(g_bootDmaPacketBufferA);
    current = 0;
}

DmaPacketBuffers g_dmaPacketBuffers __attribute__((aligned(8)));
