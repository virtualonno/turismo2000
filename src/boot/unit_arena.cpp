#include "type_info.h"
#include "unit_arena.h"

_UnitArenaBase::~_UnitArenaBase()
{
    releaseMemory();
}

_UnitArenaBase::_UnitArenaBase()
{
    memory = 0;
    size = 0;
    unitSize = 0;
    freeHead = 0;
    usedCount = 0;
    freeCount = 0;
}

/* Leaves the list of free units empty. */
_UnitArenaBase::_UnitArenaBase(char *memory, int size, int unitSize)
{
    this->memory = memory;
    this->size = size;
    this->unitSize = unitSize;
    freeHead = 0;
    usedCount = 0;
    freeCount = 0;
}

char *_UnitArenaBase::releaseMemory()
{
    char *previous = memory;
    memory = 0;
    size = 0;
    unitSize = 0;
    freeHead = 0;
    return previous;
}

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

void *_UnitArenaBase::allocate(int)
{
    FreeUnit *unit = freeHead;
    freeHead = unit->next;
    --freeCount;
    ++usedCount;
    return unit;
}

void _UnitArenaBase::free(void *memory)
{
    FreeUnit *unit = (FreeUnit *)memory;
    unit->next = freeHead;
    freeCount++;
    usedCount--;
    freeHead = unit;
}

int _UnitArenaBase::getUsedCount()
{
    return usedCount;
}

int _UnitArenaBase::getFreeCount()
{
    return freeCount;
}

extern char g_unitArenaBaseTypeName[];
extern "C" int *getUnitArenaBaseTypeInfo()
{
    if (!__ti14_UnitArenaBase[0])
        __rtti_user(__ti14_UnitArenaBase, g_unitArenaBaseTypeName);
    return __ti14_UnitArenaBase;
}
