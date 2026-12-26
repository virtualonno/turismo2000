#ifndef PGL_DISPLAY_STATE_H
#define PGL_DISPLAY_STATE_H

struct PglDmaTag;

/* The registers of a DMA channel. */
struct PglDmaChannel {
    unsigned int chcr, unused4[3];
    const unsigned long *madr;
    unsigned int unused20[3];
    unsigned int qwc, unused36[3];
    const struct PglDmaTag *tadr;
    unsigned int unused52[3];
    unsigned int asr0, unused68[3];
    unsigned int asr1, unused84[11];
    unsigned int sadr;
};

struct PglWaiter {
    struct PglWaiter *next;
    int id;
};

/* Shared by the VBlank, VIF1 and DMA handlers. Each DMA channel has
   a stopped byte followed by the busy byte polled by the submitter. */
struct PglDisplayState {
    unsigned long frames, last;
    void (*vblank)(int);
    unsigned char parity;
    struct { unsigned char stopped, busy; } channel[3];
    signed char vifCount, gifCount;
    struct PglWaiter *waiters;
    unsigned long counters[2];          /* sums of the CPU's performance counters, never read */

    unsigned long pmode, smode2, dispfb, display, bgcolor, imr;
    unsigned short dby, dbx;
    short x, y;
    unsigned short width, height;
    unsigned short screenWidth, screenHeight;
    unsigned char rev, interlace, standard, frame;

    int unused124;
    int vblankId;
    int dmaId[3];
    int unused144;
    int vif1Id;
    void (*vif)(int);
    void (*gif)(int);
    int unused160;
    unsigned int interrupt;
};

typedef char PglDisplaySizeCheck[sizeof(struct PglDisplayState) == 168 ? 1 : -1];
extern struct PglDisplayState gPglDisplay;
extern struct PglDmaChannel *gPglDmaChannels[];

#endif
