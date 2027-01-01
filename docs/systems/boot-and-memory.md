# Boot and memory

Emotion Engine execution begins at `_start` (`0x00200008`, `src/app/crt0.S`), which clears `.sbss` and `.bss` from
`_fbss` (`0x002b2f80`) through `0x006f0e6f` in 16-byte quadwords (28 bytes past `_end = 0x006f0e54`, see
[findings.md](../findings.md)), installs the 1 MiB main thread stack via `SetupThread` (syscall 60 with `_gp = 0x002ba3f0`,
`_stack = 0x01f00000`, `_stack_size = 0x00100000`), and hands all remaining EE main RAM above `_end` to the kernel heap
via `SetupHeap` (syscall 61 with `_end` and `_heap_size = 0xffffffff`). After `FlushCache(0)` and `ei`, `_start` calls
`main()` (`src/app/main.cpp`).

## Separate allocators and lifetimes

`PAPX_902.03` keeps four distinct memory tiers separate:

| Tier | Backing source | Manager | Capacity / alignment | Lifetime |
| --- | --- | --- | --- | --- |
| Kernel / `newlib` heap | EE kernel syscall 61 (`SetupHeap`: `_end`, `0xffffffff`) | `malloc()` / `free()` via `sbrk()` | Main RAM above `0x006f0e54` | Process lifetime |
| Race object heap (`g_raceHeap`) | `malloc(0x8000)` in `initializeCarData()` | `pdistd::Allocator` (best-fit, `firstFit = 0`) | At most `0x4000` (16 KiB) passed to `addRaceHeapMemory()` | Process lifetime |
| Menu object heap (`g_menuObjectHeap`) | `malloc(0x100000)` in `runTopMenu()` | `pdistd::Allocator` (best-fit, `firstFit = 0`) | 1 MiB (`0x100000`) | Single menu visit (`runTopMenu()` to `closeTopMenu()`) |
| Course arena (`g_courseArena`) | `malloc(0x788080)` in `initializeCourseArena()` | `UnitArena<64>` | One `0x788000`-byte 64-byte-aligned unit (+128 B headroom) | Race + replay (`shutdownCourseArena()` after demo, quit, or replay) |

Movie playback allocates an independent `0xc1ec80`-byte block from `malloc()` and wraps it in a temporary
`pdistd::Allocator(0)` inside `tmpMpeg::allocateBuffers()` ([movie player](movie-player.md)).

```mermaid
flowchart TD
  S["_start() 0x00200008 -> SetupHeap(_end=0x006f0e54, 0xffffffff)"] --> H["newlib malloc() / sbrk()"]
  H -->|"initializeCarData(): malloc(0x8000)"| R["addRaceHeapMemory(ptr, 0x4000) -> g_raceHeap (Allocator::setMemory)"]
  H -->|"runTopMenu(): malloc(0x100000)"| M["g_menuObjectHeap (1 MiB) -> closeTopMenu(): free()"]
  H -->|"initializeCourseArena(): malloc(0x788080)"| C["g_courseArena UnitArena<64> (1 unit = 0x788000 B) -> shutdownCourseArena(): free()"]
  H -->|"tmpMpeg::allocateBuffers(): malloc(0xc1ec80)"| V["movie temporary pdistd::Allocator -> freeBuffers(): free()"]
```

## `pdistd::Allocator` mechanics

Declared in `include/system/pdistd.h` and implemented in `src/system/allocator.cpp`, `pdistd::Allocator` maintains two intrusive
doubly-linked lists inside each 16-byte `Allocator::Block` header (`previous`, `next`, `previousFree`, `nextFree`). All race
classes (`RaceBase`, `RaceCourse`, `RaceEntryBase`, `RaceEntryCar`, `RaceContext`, `RacePS2Festival`,
`RacePS2FestivalEntry` in `src/race/entry_factory.cpp`) overload `operator new` and `operator delete` to allocate from
`g_raceHeap` at 16-byte alignment; all `gt2k_menu::Object` subclasses allocate from `g_menuObjectHeap`.

- **Region setup:** `Allocator::setMemory()` rounds the incoming base pointer up to a 16-byte boundary, deducts that
  displacement from `size`, and rounds `size` down to 16 bytes. In `initializeCarData()`, `malloc(0x8000)` supplies
  `0x4000` bytes to `addRaceHeapMemory()`, so an aligned base exposes 16,384 bytes including headers and a 1-byte
  misalignment exposes 16,368 bytes ([findings.md](../findings.md)).
- **Critical section:** `Allocator::allocate()` and `Allocator::free()` bracket list manipulation with
  `disableInterrupts()` (`eeDisableInterruptsSave()`, looping `di; sync.p; mfc0` until CP0 Status bit `0x10000` clears)
  and `restoreInterrupts()`. Because `restoreInterrupts()` runs `ei` only when the saved status bit was zero, entering
  with interrupts enabled exits without executing `ei` ([findings.md](../findings.md)).
- **Search and splitting:** `blockAlignment()` enforces at least `sizeof(Allocator::Block) = 16` bytes. Requested payload
  size rounds up to a multiple of `alignment`, plus 16 bytes for the header (`need`). In best-fit mode (`firstFit == 0`),
  equal-size candidates replace the prior `best` because the test is `blockSize <= bestSize`; in first-fit mode, the
  loop breaks on the first adequate block. After `alignBlock()` aligns the payload pointer (returning gaps of at least
  32 bytes to the free list via `splitBlock()`), `allocate()` splits any trailing remainder only when
  `bestSize >= need + 2 * sizeof(Block)` (`need + 32`).
- **Coalescing:** `Allocator::free()` coalesces with an adjacent free predecessor (or shifts the first block back to
  `start` via `moveToStart()` if it had an alignment prefix) and an adjacent free successor before pushing the block to
  `freeList`.

### Worked allocation boundary trace

Consider a fresh 16-byte-aligned free block in `g_raceHeap` when requesting 17 bytes at alignment 16:

1. `alignment = 16`. `alignUp(17, 16) = 32`. Including the 16-byte header, `need = 32 + 16 = 48` bytes.
2. Because `block + 1` is already 16-byte aligned, `pad = 0` and `alignBlock()` returns `block` unchanged.
3. Splitting requires `bestSize >= 48 + 32 = 80` bytes:
   - An 80-byte block splits via `Allocator::splitBlock()`, keeping 48 bytes for the allocation and pushing a 32-byte
     free block (16-byte header + 16-byte payload) onto `freeList`.
   - A 64-byte block satisfies `64 >= 48` but fails `64 >= 80`, so it does not split; the caller consumes all 64 bytes
     until `Allocator::free()` returns them.

## Fixed-size course arena (`UnitArena<64>`)

`_UnitArenaBase` (`src/system/unit_arena.cpp`, `include/system/unit_arena.h`) implements an O(1) free-list pool of uniform blocks.
`UnitArena<64>::buildFreeList()` (`include/system/unit_arena.h`, instantiated by `g_courseArena` in `src/race/course_loader.cpp`) rounds the base up to 64 bytes and rounds `unitSize` up
to a multiple of 64 bytes, chaining every whole unit that fits before `memory + size`. `initializeCourseArena()` passes
`size = 0x788080` and `unitSize = 0x788000` (scene `0x700000` + `CourseData` `0x80000` + `EnemyLines` `0x8000`), leaving
128 bytes of alignment headroom so exactly one 64-byte-aligned course block is always built regardless of `malloc()`
alignment. `RaceCourse::load()` allocates that unit once; replay keeps it mapped until `shutdownCourseArena()` unloads
every registered `RaceCourse` and frees the backing allocation.

Proof: `src/app/crt0.S`, `_start`; `src/app/main.cpp`, `initializeCarData()`; `src/system/allocator.cpp`, `Allocator::setMemory()`, `Allocator::allocate()`, `Allocator::splitBlock()`, `Allocator::free()`; `src/race/entry_factory.cpp`, `addRaceHeapMemory()`; `src/menu/top_menu.cpp`, `runTopMenu()`, `closeTopMenu()`; `src/race/course_loader.cpp`, `initializeCourseArena()`, `shutdownCourseArena()`, `g_courseArena`; `src/system/unit_arena.cpp`; `include/system/pdistd.h`; `include/system/unit_arena.h`, `UnitArena<64>::buildFreeList()`.
