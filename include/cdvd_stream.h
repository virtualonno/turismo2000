#ifndef CDVD_STREAM_H
#define CDVD_STREAM_H

#include <libcdvd.h>

/* A file streamed from disc through a ring buffer in IOP memory. */
class CdvdStream {
public:
    enum { SECTOR_SIZE = 2048, RING_SECTORS = 80 };

    CdvdStream();
    ~CdvdStream();

    int open();
    int close();
    int search(const char *name, int *fileSize);
    int start();

private:
    unsigned char *iopBuffer;   /* as allocated */
    unsigned char *ring;        /* aligned to 64 bytes */
    sceCdlFILE file;
    int unused40;
    int size;
    unsigned int sector;
};

#endif
