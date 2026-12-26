#include "pgl_context.h"

int __pglSetWritePixelsPacket(struct PglPacket *cursor, const union PglTransferBuffer *buffer,
                              int x, int y, int width, int height)
{
    int qwc = width * height;

    switch (buffer->frame.format) {
    case PGL_PSMCT32:
        qwc = (qwc * 4 + 15) >> 4;
        break;
    case PGL_PSMCT24:
        qwc = (qwc * 3 + 15) >> 4;
        break;
    case PGL_PSMCT16:
    case PGL_PSMCT16S:
        qwc = (qwc * 2 + 15) >> 4;
        break;
    case PGL_PSMT8:
    case PGL_PSMT8H:
        qwc = (qwc + 15) >> 4;
        break;
    case PGL_PSMT4:
    case PGL_PSMT4HL:
    case PGL_PSMT4HH:
        qwc = (qwc + 31) >> 5;
        break;
    default:
        printf("%s: Invalid enumerate.\n", "__pglSetWritePixelsPacket");
        break;
    }

    PGL_PUT(cursor, GIF_PACKED_AD, PGL_OPEN_WRITES_TAG(4));
    PGL_PUT_WORDS(cursor, GS_REG_BITBLTBUF, 0, buffer->word);
    PGL_PUT_WORDS(cursor, GS_REG_TRXPOS, 0, ((unsigned int)y << 16) | x);
    PGL_PUT_WORDS(cursor, GS_REG_TRXREG, width, height);
    PGL_PUT(cursor, GS_REG_TRXDIR, 0);
    PGL_SET(cursor, 0, PGL_IMAGE_TAG(qwc));
    return qwc;
}

void pglWritePixels(unsigned int base, int format, int stride, int x, int y, int width, int height,
                    const unsigned char *pixels)
{
    union PglTransferBuffer dst;
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet;
    int qwc;

    dst.frame.base = base >> 6;
    dst.frame.stride = stride >> 6;
    dst.frame.format = format;
    packet = ctx->packet;
    packet->data = PGL_DMA_CNT | 6;
    packet->reg = (unsigned long)(PGL_VIF_DIRECTHL | 6) << 32;
    ctx->packet = packet + 7;
    ((struct PglDmaTag *)packet)->vif0 = PGL_VIF_FLUSH;
    qwc = __pglSetWritePixelsPacket(packet + 1, &dst, x, y, width, height);
    PGL_APPEND_IMAGE(ctx, qwc, pixels);
}
