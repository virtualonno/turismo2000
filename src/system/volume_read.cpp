#include "c_library.h"
#include "volume.h"

extern "C" void *loadVolumeFile(const char *path, void *dst, int size)
{
    int sector;
    void *allocated = 0;
    int length = findVolumeFile(path, &sector);
    if (length < 0)
        return 0;
    int sectors = (length + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;
    if (!size)
        size = sectors * DISC_SECTOR_SIZE;
    if (!dst) {
        dst = malloc(size);
        allocated = dst;
    }
    if (readDiscSectors((unsigned char *)dst, sector, sectors) < 0) {
        free(allocated);
        return 0;
    }
    return dst;
}
