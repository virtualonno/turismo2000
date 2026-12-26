/* The pool for the course files, which the C++ units know as UnitArena<64>.
 * Section: .data (0x0026B1F0..0x0026B20C, 28 bytes)
 */

struct UnitArena {
    char *memory;
    int size, unitSize;
    void *freeHead;
    int usedCount, freeCount;
    const struct VtableEntry *vtable;
};

struct UnitArena g_courseArena = { 0 };
