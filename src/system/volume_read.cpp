/* Volume archive file loading built on the disc sector reader. */
#include "c_library.h"
#include "volume.h"

/* Load a volume file, allocating storage when the caller provides no buffer. */
extern "C" void *loadVolumeFile(const char *path, void *destination, int size)
{
    int sector;
    void *allocated = 0;
    int length = findVolumeFile(path, &sector);
    if (length < 0)
        return 0;
    int sectors = (length + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE;
    if (!size)
        size = sectors * DISC_SECTOR_SIZE;
    if (!destination) {
        destination = malloc(size);
        allocated = destination;
    }
    if (readDiscSectors((unsigned char *)destination, sector, sectors) < 0) {
        free(allocated);
        return 0;
    }
    return destination;
}
