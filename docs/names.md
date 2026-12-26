# Naming conventions and provenance

`PAPX_902.03` ships stripped of a symbol table. Original names survive in RTTI type strings, diagnostic messages,
opened file paths, and published Sony/GNU library archives. All other identifiers in this repository are descriptive
names chosen from verified runtime behaviour and data layout; they do not claim to recover Polyphony Digital's original
source spellings. [glossary.md](glossary.md) lists all surviving names and spelling conventions.

## Surviving original names

| Provenance source | Scope | Examples |
| --- | --- | --- |
| C++ RTTI (`type_info`) | 69 classes (53 game classes and 16 `libgcc` runtime classes). Slot 0 of each GNU v2 virtual table points to the class's type-info function, tying constructors, destructors, and virtual methods directly to their class name. | `gt2k_menu::SideRuler`, `RacePS2Festival`, `pdistd::Allocator` |
| Diagnostic and assertion strings | 42 `pgl`/`pglu` routines, `__cdsinit`, `__cdstart`, `__cdstop`, `CdvdStream`, `sendToIOP2area`, `tmpMpeg::fini`, and three source filenames (`tmpmpeg.cxx`, `videodec.c`, `vsprintf.cxx`). | `pglNewFrame`, `tmpmpeg.cxx`, `videodec.c`, `vsprintf.cxx` |
| Published library archives | Sony PS2 Runtime Library 1.4.4, `newlib`, `fdlibm`, and `libgcc` routines matched against published period archives keep their upstream names. | `sceSifCallRpc`, `vfprintf`, `__ieee754_atan2f` |
| Disc and archive strings | External paths opened by the executable. | `gt2k.vol`, `oldcourse/seattle.crs`, `menu/texture.img` |

Names from the first three categories are kept verbatim.

## Descriptive names and compiler copies

Where no string, RTTI record, or archive member supplies a name, identifiers are assigned from verified callers, vtable
slots, and memory layouts:

- **Non-polymorphic classes and structs:** `ee-gcc` emits RTTI only for classes with virtual functions. Types such as
  `UTexPool`, `AppDisplay`, `BackgroundSurface`, `CarModel`, `RaceCourse`, `RaceContext`, `EntrySound`, `ScriptTrack`,
  `MenuRange`, and plain C records carry descriptive names.
- **Data and method members:** RTTI names classes, not members. Virtual method names follow vtable slots and call sites;
  fields follow reads, writes, units, and fixed-point scales.
- **Emitted template and inline copies:** `ee-gcc 2.9-ee-990721` emits template and inline member bodies in each C++
  translation unit that instantiates them (`Transitive<1>::update()` and `Transitive<2>::update()` from
  `include/menu/menu_transitive.h`), and the original link retained each per-unit copy. Out-of-line inline members emitted
  through `#pragma implementation` carry their native GNU v2 C++ mangled symbols.
- **Type-info helpers:** `ee-gcc` emits GNU v2 RTTI (`__tf*` / `__ti*`) natively for game C++ polymorphic classes;
  a manual RTTI initializer using `include/system/type_info.h` remains only for anonymous-namespace `PrintTarget` in
  `src/system/vsprintf.cpp` (whose compiler-generated mangled name includes the retail build salt `aUbw41`).
- **Common-block ordering:** all initialized and zero-initialized globals live in their owning C/C++ translation units;
  linker-placed `SHN_COMMON` symbols (RTTI descriptors, `errno`, `gPglContext`, `gPglDisplay`, and
  `gPrintTargetTypeInfo`) follow Sony GNU `ld 2.9` size-clamped alignment and `-G8` `.sbss` routing declared under
  `config/gt2000/`.

## Symbols whose spelling affects generated code

In five routines, `ee-gcc 2.9-ee-990721`'s global common-subexpression elimination (`gcse.c`) inserts hoisted symbol
addresses into a hash table keyed by the assembler symbol spelling. When two hoisted addresses have equal priority,
saved register allocation follows their hash-table bucket order; a name hashing into an earlier bucket swaps two saved
registers without changing any other instruction.

The hash function starts at unsigned 32-bit `v = 0`, computes `v = v * 129 + byte` for every byte of the assembler name
(mangled name for C++ linkage), and adds `8320`.

| Symbol | Affected routine | Required bucket condition | Competing symbol |
| --- | --- | --- | --- |
| `applyMenuDefaultRenderState` (`0x00210b08`) | `createMenuTitle()` (`0x00203168`) | `v % 211 >= 202` | `g_menuObjectHeap` |
| | `createMenuColorUnits()` (`0x00203dc0`) | `v % 597 >= 84` | `gt2k_menu::Drawable` vtable |
| | `createMenuCarReflection()` (`0x002025c0`) | `v % 135 >= 66` | `gt2k_menu::Drawable` vtable |
| `applyMenuBackdropGradientRenderState` (`0x002015b8`) | `createMenuBackdropGradients()` (`0x00201ae0`) | `v % 135 >= 66` | `gt2k_menu::Drawable` vtable |
| `gCdvdInitMode` (`0x006e7690`) | `sceCdInit()` | `v % 49 >= 13` | `gCdvdInitBindStatus` |

Renaming either competing symbol or altering the number of GCSE expressions in an affected routine shifts the divisor
or threshold. These five bounds were measured by randomized symbol-rename trials (144 hoisted symbols across 82 units,
32 trials each) and checked at `threshold - 1`, `threshold`, and `threshold + 1`. Because the constraint compares two
hashes modulo a routine-local table size, it fixes only an inequality, not Polyphony Digital's original spellings.
