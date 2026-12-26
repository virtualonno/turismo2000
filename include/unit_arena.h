#ifndef UNIT_ARENA_H
#define UNIT_ARENA_H

#pragma interface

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

    /* GNU v2 places the vtable pointer immediately after freeCount. */
    void setVtable(const struct VtableEntry *vtable)
    {
        const struct VtableEntry **slot = (const struct VtableEntry **)(&freeCount + 1);
        *slot = vtable;
    }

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

/* ALIGNMENT is a power of two. This program has the pool for 64 bytes only. */
template <unsigned int ALIGNMENT> class UnitArena;

template <> class UnitArena<64> : public _UnitArenaBase {
public:
    virtual ~UnitArena() {}

protected:
    virtual void buildFreeList();
};

#endif
