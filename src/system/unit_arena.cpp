/* Fixed-size unit pool base class backed by a caller-supplied buffer. */

#include "unit_arena.h"

/* Releases the backing buffer on destruction. */
_UnitArenaBase::~_UnitArenaBase()
{
    releaseMemory();
}

/* Constructs an empty arena with no backing buffer. */
_UnitArenaBase::_UnitArenaBase()
{
    memory = 0;
    size = 0;
    unitSize = 0;
    freeHead = 0;
    usedCount = 0;
    freeCount = 0;
}

/* Binds a backing buffer and unit size while leaving the free list empty. */
_UnitArenaBase::_UnitArenaBase(char *memory, int size, int unitSize)
{
    this->memory = memory;
    this->size = size;
    this->unitSize = unitSize;
    freeHead = 0;
    usedCount = 0;
    freeCount = 0;
}

/* Detaches the backing buffer, clears pool state, and returns the previous buffer. */
char *_UnitArenaBase::releaseMemory()
{
    char *previous = memory;
    memory = 0;
    size = 0;
    unitSize = 0;
    freeHead = 0;
    return previous;
}

/* Replaces the backing buffer, rebuilds the free list, and returns the previous buffer. */
char *_UnitArenaBase::setMemory(char *memory, int size, int unitSize)
{
    char *previous = releaseMemory();
    this->memory = memory;
    this->size = size;
    this->unitSize = unitSize;
    freeHead = 0;
    buildFreeList();
    return previous;
}

/* Pops and returns one unit from the free list (size argument is ignored). */
void *_UnitArenaBase::allocate(int)
{
    FreeUnit *unit = freeHead;
    freeHead = unit->next;
    --freeCount;
    ++usedCount;
    return unit;
}

/* Pushes a previously allocated unit back onto the head of the free list. */
void _UnitArenaBase::free(void *memory)
{
    FreeUnit *unit = (FreeUnit *)memory;
    unit->next = freeHead;
    freeCount++;
    usedCount--;
    freeHead = unit;
}

/* Returns the number of currently allocated units. */
int _UnitArenaBase::getUsedCount()
{
    return usedCount;
}

/* Returns the number of units remaining on the free list. */
int _UnitArenaBase::getFreeCount()
{
    return freeCount;
}
