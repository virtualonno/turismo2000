#ifndef PDISTD_H
#define PDISTD_H

#pragma interface

/* Polyphony's own runtime classes. The type information names the namespace. */
namespace pdistd {
/* Heap over one range of memory. Every block starts with a header that links it
   to its neighbours; free blocks are linked through a second list. */
class Allocator {
public:
    struct Block;

    /* With firstFit set, a request takes the first free block that is large
       enough, otherwise the smallest one. */
    Allocator(unsigned int firstFit);
    Allocator(void *memory, unsigned int size, unsigned int firstFit);
    virtual ~Allocator();

    void clear()
    {
        start = 0;
        end = 0;
        first = 0;
        freeList = 0;
    }
    int returnZero() { return 0; }

    /* Both return the start of the range that was managed until now. */
    Allocator::Block *setMemory(void *memory, unsigned int size);
    Allocator::Block *releaseMemory();

    void *allocate(unsigned int size, unsigned int align);
    void free(void *memory);

private:
    Allocator::Block *alignBlock(Block *block, unsigned int align);
    void moveToStart(Block *block);
    Allocator::Block *splitBlock(Block *block, unsigned int size);
    void joinBlocks(Block *block, Block *next);
    void addFreeBlock(Block *block);
    void removeFreeBlock(Block *block);

    Block *start, *end;
    Block *first;               /* start, or behind it when the first block had to be aligned */
    Block *freeList;
    unsigned int firstFit;
};

}

#endif
