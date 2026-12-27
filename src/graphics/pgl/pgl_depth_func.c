/* Depth comparison mode selection and GS TEST.ZTST lookup table. */
#include "pgl_context.h"

void pglDepthFunc(unsigned int func)
{
    struct PglContext *ctx = &gPglContext;

    if (func & ~7U)
        printf("%s: Invalid enumerate.\n", "pglDepthFunc");
    if (func >= PGL_EQUAL)          /* the GS compares depths in four ways only */
        printf("%s: Unsupported function.\n", "pglDepthFunc");
    ctx->depthFunc = gPglDepthTests[func];
    if (ctx->depthTest) {
        ctx->test.ztst = ctx->depthFunc;
        ctx->dirty |= PGL_DIRTY_TEST;
    }
}

/* Maps PGL_NEVER..PGL_LEQUAL to GS TEST.ZTST (LESS->GREATER, LEQUAL->GEQUAL for inverted Z). */
unsigned char gPglDepthTests[8] __attribute__((section(".data"))) = { 0, 1, 3, 2 };
