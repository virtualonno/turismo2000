#include "ee_cpu.h"
#include "pdistd.h"
#include "type_info.h"

namespace pdistd {
/* Turns interrupts off and returns whether they were on. The loop repeats the instruction until
   the status register shows that it took effect. */
static inline int disableInterrupts()
{
    return eeDisableInterruptsSave();
}

/* The test is the wrong way round: interrupts that were on before stay off. */
static inline void restoreInterrupts(long enabled)
{
    if (!enabled)
        eeEnableInterruptsBarrier();
}

static inline unsigned int blockAlignment(unsigned int align)
{
    return align < sizeof(Allocator::Block) ? sizeof(Allocator::Block) : align;
}

static inline unsigned int alignUp(unsigned int value, unsigned int align)
{
    unsigned int mask = align - 1;
    return (value + mask) & ~mask;
}

Allocator::Allocator(unsigned int newFirstFit)
{
    firstFit = newFirstFit;
    clear();
}

Allocator::Allocator(void *memory, unsigned int size, unsigned int newFirstFit)
{
    firstFit = newFirstFit;
    setMemory(memory, size);
}

Allocator::~Allocator()
{
    clear();
}

/* Moves the header up so that the memory behind it is aligned. A gap that is too
   small for a block of its own goes to the block in front. */
Allocator::Block *Allocator::alignBlock(Block *block, unsigned int align)
{
    unsigned int data = (unsigned int)(block + 1);
    unsigned int mask = align - 1;
    unsigned int aligned = (data + mask) & ~mask;
    if (data == aligned)
        return block;
    unsigned int gap = aligned - data;
    Block *result;
    if (gap < 2 * sizeof(Block)) {
        result = (Block *)aligned - 1;
        Block *prev = block->prev;
        Block *next = block->next;
        result->prev = prev;
        result->next = next;
        if (prev)
            prev->next = result;
        else
            first = result;
        if (next < end)
            next->prev = result;
    } else {
        result = splitBlock(block, gap);
        addFreeBlock(block);
    }
    return result;
}

/* Gives the gap in front of the first block back to it. */
void Allocator::moveToStart(Block *block)
{
    Block *moved = start;
    Block *next = block->next;
    first = moved;
    moved->prev = 0;
    moved->next = next;
    if (next < end)
        next->prev = moved;
}

Allocator::Block *Allocator::splitBlock(Block *block, unsigned int size)
{
    Block *next = block->next;
    Block *rest = (Block *)((char *)block + size);
    if (next < end)
        next->prev = rest;
    rest->next = next;
    block->next = rest;
    rest->prev = block;
    return rest;
}

void Allocator::joinBlocks(Block *block, Block *next)
{
    block->next = next->next;
    if (block->next < end)
        block->next->prev = block;
}

void Allocator::addFreeBlock(Block *block)
{
    Block *head = freeList;
    block->prevFree = 0;
    block->nextFree = head;
    if (head)
        head->prevFree = block;
    freeList = block;
}

void Allocator::removeFreeBlock(Block *block)
{
    Block *prev = block->prevFree;
    Block *next = block->nextFree;
    if (prev)
        prev->nextFree = next;
    else
        freeList = next;
    if (next)
        next->prevFree = prev;
}

Allocator::Block *Allocator::setMemory(void *memory, unsigned int size)
{
    Block *old = start;
    int aligned = ((int)memory + 15) & ~15;
    size -= aligned - (int)memory;
    size &= ~15;
    start = (Block *)aligned;
    end = (Block *)(aligned + size);
    first = start;
    freeList = start;
    start->prev = 0;
    start->next = end;
    start->prevFree = 0;
    start->nextFree = 0;
    return old;
}

Allocator::Block *Allocator::releaseMemory()
{
    Block *old = start;
    clear();
    return old;
}

void *Allocator::allocate(unsigned int size, unsigned int align)
{
    unsigned int alignment = blockAlignment(align);
    unsigned int need = alignUp(size, alignment) + sizeof(Block);
    long enabled = disableInterrupts();

    Block *block = freeList;
    unsigned int takeFirst = firstFit;
    Block *best = 0;
    unsigned int bestSize = 0;
    for (; block; block = block->nextFree) {
        unsigned int data = (unsigned int)(block + 1);
        unsigned int pad = alignUp(data, alignment) - data;
        unsigned int blockSize = block->size();
        if (blockSize < need + pad)
            continue;
        if (!best || blockSize <= bestSize) {
            best = block;
            bestSize = blockSize;
            if (takeFirst)
                break;
        }
    }

    if (best) {
        removeFreeBlock(best);
        best = alignBlock(best, alignment);
        bestSize = best->size();
        if (bestSize >= need + 2 * sizeof(Block))
            addFreeBlock(splitBlock(best, need));
        best->markUsed();
    }

    restoreInterrupts(enabled);
    return best ? (void *)(best + 1) : 0;
}

void Allocator::free(void *memory)
{
    Block *block = (Block *)memory - 1;
    long enabled = disableInterrupts();

    Block *prev = block->prev;
    if (prev) {
        if (prev->prevFree != Block::inUse()) {
            removeFreeBlock(prev);
            joinBlocks(prev, block);
            block = prev;
        }
    } else {
        moveToStart(block);
    }

    Block *next = block->next;
    if (next < end && next->prevFree != Block::inUse()) {
        removeFreeBlock(next);
        joinBlocks(block, next);
    }
    addFreeBlock(block);
    restoreInterrupts(enabled);
}

}

/* The next two are out-of-line copies of inline members of the class. */
int returnZero()
{
    return 0;
}

void clearAllocator(pdistd::Allocator *allocator)
{
    allocator->clear();
}

extern "C" int *getAllocatorTypeInfo()
{
    if (!__tiQ26pdistd9Allocator[0])
        __rtti_user(__tiQ26pdistd9Allocator, "Q26pdistd9Allocator");
    return __tiQ26pdistd9Allocator;
}
