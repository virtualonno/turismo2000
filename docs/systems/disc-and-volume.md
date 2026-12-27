# Disc and volume

All non-streamed game assets live inside a single sector-aligned disc archive, `GT2K.VOL`, read through 2,048-byte CD
sectors (`DISC_SECTOR_SIZE = 2048`). `src/system/disc_read.cpp`, `src/system/volume_directory.cpp`, and
`src/system/volume_read.cpp` layer archive lookup and synchronous sector reads atop Sony's `libcdvd` RPC client
(`src/sdk/libcdvd/cdvd_rpc.c`, `include/system/volume.h`), separate from the asynchronous CD streaming paths used by `RACE.PCM`
([banks, sequencer, and stream](banks-sequencer-and-stream.md)) and `.PSS` movies ([movie player](movie-player.md)).

## Directory buffer and read pipeline

At startup, `main()` calls `openVolume("gt2k.vol")`:

1. `findDiscFile()` builds `"\\GT2K.VOL;1"` in a 128-byte stack buffer (uppercasing letters), waits for
   `sceCdDiskReady(0) != SCECdNotReady`, calls `sceCdSearchFile()`, clears any error with `sceCdGetError()`, and stores
   the archive's starting logical sector number in `g_volumeSector` (returning `0` on failure).
2. `readDiscSectors()` reads 2 sectors (4,096 bytes) from `g_volumeSector` into the `.bss` buffer `g_volumeDirectory`
   (`0x006e31d0`, in `src/system/volume_directory.cpp`).

```mermaid
flowchart TD
  O["openVolume('gt2k.vol')"] --> F["findDiscFile() -> sceCdSearchFile('\\GT2K.VOL;1') -> g_volumeSector"]
  F --> D["readDiscSectors(g_volumeDirectory 0x006e31d0, g_volumeSector, 2) [4096 B]"]
  L["loadVolumeFile(path, destination, size)"] --> V["findVolumeFile() -> compareVolumeName()"]
  V -->|"miss (-1)"| N["return 0"]
  V -->|"hit (length, sector)"| A["sectors = ceil(length / 2048); if !destination malloc(size ? size : sectors*2048)"]
  A --> R["readDiscSectors(destination, sector, sectors)"]
  R --> C["sceCdDiskReady(0) -> spin sceCdRead() -> sceCdSync(0) -> wait sceCdGetReadPos()==0 -> retry while sceCdGetError()"]
```

## Lookup, capacity, and retry semantics

- **Big-endian directory walk:** `findVolumeFile()` scans `g_volumeDirectory` until `*p == 0`. Each entry starts with
  1-byte `length`, followed by `length` ASCII name bytes, a 4-byte big-endian relative sector offset, and a 4-byte
  big-endian file length (`readBigEndian()`). `compareVolumeName()` compares `length` bytes and then one extra byte
  (`*entry - *name`), relying on the most-significant byte of the 32-bit sector offset being `0x00` to act as the
  entry's NUL terminator ([formats.md](../formats.md)). On a match, `*sector = relativeSector + g_volumeSector` and the
  exact byte length is returned; on miss, `findVolumeFile()` returns `-1` and `loadVolumeFile()` returns `0`.
- **Whole-sector reads and allocation size:** `loadVolumeFile()` computes `sectors = (length + 2047) / 2048`. When the
  caller passes `size == 0`, `size` defaults to `sectors * 2048` bytes; when `destination == 0`, `malloc(size)` allocates the
  destination buffer. Passing an explicit `size` changes only the `malloc()` byte count (when `destination == 0`) and never
  reduces the `sectors` argument passed to `readDiscSectors()`. Callers supplying a fixed destination buffer (such as
  `RaceCourse::load()` passing `0x700000`, `0x80000`, and `0x8000` into `g_courseArena`) must therefore leave whole-sector
  headroom.
- **Unconditional retry loop:** `readDiscSectors()` configures `SCECdSpinNom` and `SCECdSecS2048` with `trycount = 0`,
  loops until `sceCdRead()` accepts the command, calls `sceCdSync(0)`, spins while `sceCdGetReadPos()` is nonzero, and
  repeats the entire read whenever `sceCdGetError()` is nonzero. It always returns `0` once a read completes without
  error, so the `if (readDiscSectors(...) < 0)` free-and-return-null branch in `loadVolumeFile()` is unreachable through
  this implementation.

### Worked lookup and sector boundary trace

Suppose `g_volumeSector = 100` and `g_volumeDirectory` begins with the 10-byte entry
`01 61 00 00 00 03 00 00 08 01` followed by `00`:

1. `findVolumeFile("a", &sector)` reads `length = 1`. `compareVolumeName()` matches `'a'` (`0x61`) and then compares
   the following byte `0x00` (high byte of sector offset `0x00000003`) against `'\0'`, returning `0`.
2. `readBigEndian(p)` reads `3`, writing `*sector = 100 + 3 = 103`. `readBigEndian(p + 4)` returns `0x00000801 = 2049`
   bytes.
3. In `loadVolumeFile("a", 0, 0)`, `sectors = (2049 + 2047) / 2048 = 2`. Default `size` becomes `2 * 2048 = 4096`
   bytes, `malloc(4096)` allocates the buffer, and `readDiscSectors()` reads 2 sectors starting at LBA 103.
4. For a 2,048-byte file (`0x00000800`), `sectors = (2048 + 2047) / 2048 = 1` and default allocation is 2,048 bytes.
5. For `"b"`, `compareVolumeName()` returns `'a' - 'b' = -1`, advances `p` by `1 + 8 = 9` bytes to the `00` sentinel,
   and `findVolumeFile()` returns `-1`, causing `loadVolumeFile()` to return `0` without calling `malloc()`.

Proof: `src/system/disc_read.cpp`, `findDiscFile()`, `readDiscSectors()`; `src/system/volume_directory.cpp`, `openVolume()`, `compareVolumeName()`, `findVolumeFile()`, `g_volumeDirectory`; `src/system/volume_read.cpp`, `loadVolumeFile()`; `src/sdk/libcdvd/cdvd_rpc.c`, `sceCdSearchFile()`, `sceCdRead()`, `sceCdSync()`; `include/system/volume.h`.
