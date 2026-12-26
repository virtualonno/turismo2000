#include <eekernel.h>
#include <sifdev.h>
#include "c_library.h"
#include "cdvd_stream.h"

extern "C" {
int __cdsinit(unsigned char *);
}

CdvdStream::CdvdStream()
{
}

CdvdStream::~CdvdStream()
{
}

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

/* The next three carry the names that their messages give. */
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

int CdvdStream::close()
{
    if (sceSifFreeIopHeap(iopBuffer)) {
        printf("free IOP ring buffer failed.\n");
        return 1;
    }
    return __cdstop();
}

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

int CdvdStream::start()
{
    sceCdRMode mode;
    mode.trycount = 0;
    mode.spindlctrl = SCECdSpinStm;
    mode.datapattern = SCECdSecS2048;
    return __cdstart(sector, &mode);
}
