#include "ee_cpu.h"
#include "ee_kernel_calls.h"
#include "pgl_context.h"

void pglEndFrame(void)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *end0, *end1;

    if (!ctx->inFrame) {
        PGL_ERROR("pglEndFrame", "No current frame");
        return;
    }
    if (!ctx->path) {
        pglLinkChain(ctx->tail[0], ctx);
        end0 = ctx->packet;
        end1 = ctx->tail[1];
    } else {
        pglLinkChain(ctx->tail[1], ctx);
        end0 = ctx->tail[0];
        end1 = ctx->packet;
    }
    pglEndChain(end0);
    pglEndChain(end1);
    ctx->inFrame = 0;
    ctx->packet++;
    PGL_CHECK_BUFFER(ctx, "pglEndFrame");
    eeSync();
    FlushCache(0);
}
