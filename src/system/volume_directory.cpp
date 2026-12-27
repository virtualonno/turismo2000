/* Directory reader and path lookup for the packed disc volume archive. */

#include "volume.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

static int g_volumeSector = 0;
static unsigned char g_volumeDirectory[4096] __attribute__((aligned(16)));

/* Locates the named volume on disc and loads its two-sector directory header. */
extern "C" void openVolume(const char *name)
{
    g_volumeSector = findDiscFile(name);
    readDiscSectors(g_volumeDirectory, g_volumeSector, 2);
}

/* The byte behind the name of an entry is the highest one of its sector. It is always 0, so
   it ends the name just as in a string. */
extern "C" int compareVolumeName(const char *entry, const char *name, int length)
{
    while (length--) {
        if (*entry != *name)
            return *entry - *name;
        ++entry;
        ++name;
    }
    return *entry - *name;
}

static inline unsigned int readBigEndian(const unsigned char *p)
{
    return ((unsigned int)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

/* Each entry holds the length of the name, the name, the sector and the size, both with the
   highest byte first. A length of 0 ends the list. */
extern "C" int findVolumeFile(const char *path, int *sector)
{
    unsigned char *p = g_volumeDirectory;
    while (*p) {
        int length = *p++;
        if (compareVolumeName((const char *)p, path, length) == 0) {
            p += length;
            if (sector)
                *sector = readBigEndian(p) + g_volumeSector;
            return readBigEndian(p + 4);
        }
        p += length + 8;
    }
    return -1;
}
