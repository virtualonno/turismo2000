#include "pgl_context.h"

void pglDepthBuffer(unsigned int base, unsigned int format)
{
    struct PglContext *ctx = &gPglContext;
    float converted;
    int depth;

    switch (format) {
    case PGL_PSMZ32:
        ctx->depthScale = 4294836224.0f;
        break;
    case PGL_PSMZ24:
        ctx->depthScale = 16776191.0f;
        break;
    case PGL_PSMZ16:
    case PGL_PSMZ16S:
        ctx->depthScale = 65531.0f;
        break;
    default:
        printf("%s: Invalid enumerate.\n", "pglDepthBuffer");
    }
    __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                      : "=f"(converted), "=r"(depth) : "f"(ctx->depthScale));
    ctx->vertexDepth = (unsigned int)depth | 0xff000000;
    ctx->zbuf.zbp = base >> 11;
    ctx->zbuf.psm = format;
    gPglContext.dirty |= PGL_DIRTY_ZBUF;
    pglUpdateDepthRange(ctx);
}
