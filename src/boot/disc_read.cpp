#include "volume.h"

extern "C" int readDiscSectors(unsigned char *buffer, unsigned int sector, unsigned int count)
{
    sceCdRMode mode;
    mode.trycount = 0;
    mode.spindlctrl = SCECdSpinNom;
    mode.datapattern = SCECdSecS2048;
    do {
        sceCdDiskReady(0);
        while (!sceCdRead(sector, count, buffer, &mode)) {}
        sceCdSync(0);
        while (sceCdGetReadPos()) {}
    } while (sceCdGetError());
    return 0;
}

#define BEGIN_DISC_PATH(cursor, path) \
    do { \
        (cursor) = (path); \
        *(cursor) = '\\'; \
        ++(cursor); \
    } while (0)

extern "C" int findDiscFile(const char *name)
{
    sceCdlFILE file;
    char path[128];
    char *p;
    char c;

    /* ISO 9660 names are uppercase and carry a version suffix. */
    BEGIN_DISC_PATH(p, path);
    while ((c = *name) != 0) {
        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
        *p++ = c;
        ++name;
    }
    *p++ = ';';
    *p++ = '1';
    *p = 0;
    if (sceCdDiskReady(0) == SCECdNotReady || !sceCdSearchFile(&file, path))
        return 0;
    sceCdGetError();
    return file.lsn;
}
