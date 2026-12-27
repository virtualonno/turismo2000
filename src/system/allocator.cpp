/* Free-list memory allocator (pdistd::Allocator) supporting best-fit and first-fit allocation. */

#pragma implementation "pdistd.h"

#include "ee_cpu.h"
#include "pdistd.h"

namespace pdistd {
struct Allocator::Block {
    Block *previous, *next;             /* neighbours in memory */
    Block *previousFree, *nextFree;     /* inUse() while the block is allocated */

    static Block *inUse() { return (Block *)-1; }
    unsigned int size() { return (char *)next - (char *)this; }
    void markUsed() { nextFree = previousFree = inUse(); }
};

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

/* Constructs an empty allocator with the requested fit strategy (firstFit != 0 for first-fit). */
Allocator::Allocator(unsigned int firstFit)
{
    this->firstFit = firstFit;
    clear();
}

/* Constructs an allocator bound to [memory, memory + size) with the requested fit strategy. */
Allocator::Allocator(void *memory, unsigned int size, unsigned int firstFit)
{
    this->firstFit = firstFit;
    setMemory(memory, size);
}

/* Clears allocator state on destruction. */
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
        Block *previous = block->previous;
        Block *next = block->next;
        result->previous = previous;
        result->next = next;
        if (previous)
            previous->next = result;
        else
            first = result;
        if (next < end)
            next->previous = result;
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
    moved->previous = 0;
    moved->next = next;
    if (next < end)
        next->previous = moved;
}

/* Splits block at byte offset size and links the new trailing block into the address list. */
Allocator::Block *Allocator::splitBlock(Block *block, unsigned int size)
{
    Block *next = block->next;
    Block *rest = (Block *)((char *)block + size);
    if (next < end)
        next->previous = rest;
    rest->next = next;
    block->next = rest;
    rest->previous = block;
    return rest;
}

/* Coalesces adjacent block and next in the address-ordered block list. */
void Allocator::joinBlocks(Block *block, Block *next)
{
    block->next = next->next;
    if (block->next < end)
        block->next->previous = block;
}

/* Pushes block onto the head of the doubly linked free list. */
void Allocator::addFreeBlock(Block *block)
{
    Block *head = freeList;
    block->previousFree = 0;
    block->nextFree = head;
    if (head)
        head->previousFree = block;
    freeList = block;
}

/* Unlinks block from the doubly linked free list. */
void Allocator::removeFreeBlock(Block *block)
{
    Block *previous = block->previousFree;
    Block *next = block->nextFree;
    if (previous)
        previous->nextFree = next;
    else
        freeList = next;
    if (next)
        next->previousFree = previous;
}

/* Aligns [memory, memory + size) to 16 bytes, initializes one free block, and returns the old start. */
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
    start->previous = 0;
    start->next = end;
    start->previousFree = 0;
    start->nextFree = 0;
    return old;
}

/* Clears the allocator and returns its previous start pointer. */
Allocator::Block *Allocator::releaseMemory()
{
    Block *old = start;
    clear();
    return old;
}

/* Allocates size bytes aligned to align (at least sizeof(Block)) using first-fit or best-fit. */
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

/* Frees a previously allocated block, coalescing with free neighbors and returning it to freeList. */
void Allocator::free(void *memory)
{
    Block *block = (Block *)memory - 1;
    long enabled = disableInterrupts();

    Block *previous = block->previous;
    if (previous) {
        if (previous->previousFree != Block::inUse()) {
            removeFreeBlock(previous);
            joinBlocks(previous, block);
            block = previous;
        }
    } else {
        moveToStart(block);
    }

    Block *next = block->next;
    if (next < end && next->previousFree != Block::inUse()) {
        removeFreeBlock(next);
        joinBlocks(block, next);
    }
    addFreeBlock(block);
    restoreInterrupts(enabled);
}

}
