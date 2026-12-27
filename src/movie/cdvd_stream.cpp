#include <eekernel.h>
#include <sifdev.h>
/* Opens CDVD files and manages the sector ring used by MPEG streaming. */
#include "c_library.h"
#include "cdvd_stream.h"

extern "C" {
int __cdsinit(unsigned char *);
}

/* Leaves the stream unopened until open allocates its IOP ring. */
CdvdStream::CdvdStream()
{
}

/* The caller closes the IOP ring before destroying the stream object. */
CdvdStream::~CdvdStream()
{
}

/* Allocates and initializes the aligned IOP CD streaming ring. */
int CdvdStream::open()
{
    iopBuffer = (unsigned char *)sceSifAllocIopHeap(RING_SECTORS * SECTOR_SIZE + 64);
    if (!iopBuffer) {
        printf("allocate IOP ring buffer failed.\n");
        return 1;
    }
    ring = (unsigned char *)(((unsigned int)iopBuffer + 99) & ~63);
    if (__cdsinit(ring) && iopBuffer) {
        printf("CD not ready\n");
        if (sceSifFreeIopHeap(iopBuffer))
            printf("CdvdStream:: fatal.\n");
        return 1;
    }
    return 0;
}

/* Stops sector streaming, retrying until the CDVD command is accepted. */
extern "C" int __cdstop()
{
    int count = 0;
    int result;
    do {
        if (++count > 50)
            printf("__cdstop : retry count %d\n", count);
        result = sceCdStStop();
        VSync();
    } while (!result);
    sceCdSync(0);
    return 0;
}

/* Starts sector streaming at the selected LSN, retrying until accepted. */
extern "C" int __cdstart(unsigned int sector, sceCdRMode *mode)
{
    int count = 0;
    int result;
    printf("__cdstart: lsn=%d\n", sector);
    do {
        if (++count > 50)
            printf("__cdstart : retry count %d\n", count);
        result = sceCdStStart(sector, mode);
        VSync();
    } while (!result);
    return 0;
}

/* Waits for the disc and initializes the CDVD stream ring. */
extern "C" int __cdsinit(unsigned char *buffer)
{
    int count = 0;
    int result;
    do {
        if (++count > 50)
            printf("__cdsinit:(ready) retry count %d\n", count);
        result = sceCdDiskReady(0);
        VSync();
    } while (result != 2);
    do {
        if (++count > 50)
            printf("__cdsinit:(init) retry count %d\n", count);
        result = sceCdStInit(CdvdStream::RING_SECTORS, 5, (unsigned int)buffer);
        VSync();
    } while (!result);
    return 0;
}

/* Frees the IOP ring and stops any active sector stream. */
int CdvdStream::close()
{
    if (sceSifFreeIopHeap(iopBuffer)) {
        printf("free IOP ring buffer failed.\n");
        return 1;
    }
    return __cdstop();
}

/* Resolves a CDVD path and records its LSN and byte size. */
int CdvdStream::search(const char *name, int *fileSize)
{
    if (!sceCdSearchFile(&file, name)) {
        printf("sceCdSearchFile: %s not found\n", name);
        return 1;
    }
    sector = file.lsn;
    size = file.size;
    *fileSize = size;
    return 0;
}

/* Starts the recorded file with 2048-byte sector reads. */
int CdvdStream::start()
{
    sceCdRMode mode;
    mode.trycount = 0;
    mode.spindlctrl = SCECdSpinStm;
    mode.datapattern = SCECdSecS2048;
    return __cdstart(sector, &mode);
}
