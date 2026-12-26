#include "literals.h"
#include "pgl_context.h"

void pglDepthBuffer(unsigned int base, unsigned int format)
{
    struct PglContext *ctx = &gPglContext;
    float converted;
    int depth;

    switch (format) {
    case PGL_PSMZ32:
        ctx->depthScale = g_litDepthScale32;
        break;
    case PGL_PSMZ24:
        ctx->depthScale = g_litDepthScale24;
        break;
    case PGL_PSMZ16:
    case PGL_PSMZ16S:
        ctx->depthScale = g_litDepthScale16;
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
