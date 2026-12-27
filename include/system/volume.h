#ifndef VOLUME_H
#define VOLUME_H

#include <libcdvd.h>

/* The game's files are packed in one archive on the disc, gt2k.vol. */

enum { DISC_SECTOR_SIZE = 2048 };

#ifdef __cplusplus
extern "C" {
#endif

void openVolume(const char *name);

/* Without a destination, the file goes to new memory from malloc. A size of 0 stands
   for the file's own, rounded up to sectors; otherwise it is the size of that memory.
   Returns the file's address, or 0. */
void *loadVolumeFile(const char *path, void *destination, int size);

/* Returns the size and stores the first sector, or returns -1. */
int findVolumeFile(const char *path, int *sector);

/* Both work on the disc itself. findDiscFile returns 0 if there is no such file. */
int findDiscFile(const char *name);
int readDiscSectors(unsigned char *buffer, unsigned int sector, unsigned int count);

#ifdef __cplusplus
}
#endif

#endif
