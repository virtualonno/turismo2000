#ifndef UNIT_ARENA_H
#define UNIT_ARENA_H

/* A pool of equal units in one range of memory. */
class _UnitArenaBase {
public:
    _UnitArenaBase();
    _UnitArenaBase(char *memory, int size, int unitSize);
    virtual ~_UnitArenaBase();

    /* Both return the start of the range that was managed until now. */
    char *releaseMemory();
    char *setMemory(char *memory, int size, int unitSize);

    /* Works only while there is a free unit. SIZE is not looked at. */
    void *allocate(int size);
    void free(void *memory);
    int getUsedCount();
    int getFreeCount();

protected:
    struct FreeUnit {
        FreeUnit *next;
    };

    virtual void buildFreeList() = 0;

    char *memory;
    int size, unitSize;
    FreeUnit *freeHead;
    int usedCount, freeCount;
};

/* ALIGNMENT is a power of two. */
template <unsigned int ALIGNMENT>
class UnitArena : public _UnitArenaBase {
public:
    virtual ~UnitArena() {}

protected:
    virtual void buildFreeList()
    {
        unsigned int unit = ((int)memory + (int)(ALIGNMENT - 1)) & -(int)ALIGNMENT;
        unsigned int stride = (unitSize + (int)(ALIGNMENT - 1)) & -(int)ALIGNMENT;
        unsigned int end = (int)memory + size;
        FreeUnit *head = 0;
        usedCount = 0;
        freeCount = 0;
        for (unsigned int next = unit + stride; next <= end; next += stride) {
            ((FreeUnit *)unit)->next = head;
            head = (FreeUnit *)unit;
            unit = next;
            ++freeCount;
        }
        freeHead = head;
    }
};

#endif
