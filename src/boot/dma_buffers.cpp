#include "pgl.h"
#define __EMBEDDED_CXX__
#include <new>

extern unsigned char g_bootDmaPacketBufferA[0x200000];
extern unsigned char g_bootDmaPacketBufferB[0x200000];

DmaPacketBuffers::DmaPacketBuffers()
{
    buffers[0] = (struct PglPacket *)g_bootDmaPacketBufferA;
    buffers[1] = (struct PglPacket *)g_bootDmaPacketBufferB;
    size = sizeof(g_bootDmaPacketBufferA);
    current = 0;
}

extern "C" void constructDmaPacketBuffers()
{
    new (&g_dmaPacketBuffers) DmaPacketBuffers;
}
