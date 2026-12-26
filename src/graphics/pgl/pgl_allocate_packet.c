#include "pgl_context.h"

/* Scratch memory of the display list, taken from the end of its buffer. */
struct PglPacket *pglAllocatePacket(int qwc)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet = ctx->packetEnd -= qwc;

    PGL_CHECK_BUFFER(ctx, "pglAllocatePacket");
    return packet;
}
