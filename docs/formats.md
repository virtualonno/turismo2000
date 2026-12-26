# File formats

This repository rebuilds only `PAPX_902.03`; external disc files, `GT2K.VOL` archives, `.PSS` movie streams,
`RACE.PCM`, and IOP images remain on the reader's own disc. Every format description below comes from the Emotion
Engine reader, relocator, and decoder code in `src/` and `include/`. For runtime loading lifecycles and buffer
ownership, see [disc and volume](systems/disc-and-volume.md), [course and surface](systems/course-and-surface.md),
[banks, sequencer, and stream](systems/banks-sequencer-and-stream.md), and [movie player](systems/movie-player.md).

## Disc root files

`findDiscFile()` (`src/system/disc_read.cpp`) and `loadIopModule()` (`src/app/main.cpp`) uppercase paths, prepend `\`,
and append `;1` before querying `sceCdSearchFile()` or `sceSifLoadModule()`.

| Disc path | EE reader | Role |
| --- | --- | --- |
| `\IOPRP144.IMG;1` | `src/app/main.cpp`, `initializeIop()` | Sony SDK 1.4.4 IOP reboot image |
| `\SIO2MAN.IRX;1`, `\PADMAN.IRX;1` | `src/app/main.cpp`, `loadIopModule()` | IOP controller drivers |
| `\RSPU2DRV.IRX;1`, `\LIBSD.IRX;1`, `\SDRDRV.IRX;1` | `src/app/main.cpp`, `loadIopModule()` | IOP SPU2 and sound drivers |
| `\CDSTREAM.IRX;1` | `src/app/main.cpp`, `loadIopModule()` | IOP disc PCM streaming driver |
| `\GT2K.VOL;1` | `src/system/volume_directory.cpp`, `openVolume()` | Uncompressed sector-aligned game archive |
| `\RACE.PCM;1` | `src/app/sound_banks.cpp`, `playRaceMusic()` | Streamed race music; `openCdStream()` requests `file.size - 38400` bytes |
| `\MOVIE\GT2K45.PSS;1` | `src/menu/attract_movie.cpp`, `playAttractMovie()` | Startup MPEG-2 program stream with PCM audio |
| `\MOVIE\TOPBG45.PSS;1` | `src/menu/taiken_sequence.cpp`, `TaikenSequence::initialize()` | Looping menu background MPEG-2 stream without audio |

## Archive container: `GT2K.VOL`

`openVolume()` reads the first two 2,048-byte sectors (4,096 bytes) of `GT2K.VOL` into `g_volumeDirectory`
(`0x006e31d0`). Entries are variable-length, tightly packed, and end at a zero name-length byte:

| Offset | Size (B) | Field | Encoding |
| --- | ---: | --- | --- |
| `+0` | 1 | `length` | Name byte length; `0` terminates the directory |
| `+1` | `length` | `name` | Relative archive path (e.g., `sound/menu.seq`), no explicit NUL byte |
| `+1 + length` | 4 | `sectorOffset` | Big-endian sector offset from `g_volumeSector` |
| `+5 + length` | 4 | `size` | Big-endian byte length |

Worked directory entry: bytes `01 61 00 00 00 03 00 00 08 01` at `g_volumeSector = 100` encode `length = 1`, name
`"a"`, `sectorOffset = 3` (absolute LBA 103), and `size = 2049` bytes. `compareVolumeName()` compares `length + 1`
bytes, relying on the leading zero byte of `sectorOffset` (`0x00`) to match the NUL terminator of the caller's string;
that is an assumption of the comparison routine, not a verified inventory of every sector offset on disc. `loadVolumeFile()`
always reads `ceil(size / 2048)` whole sectors (2 sectors for 2,049 bytes, 1 sector for 2,048 bytes). When `dst == 0`
and `size == 0`, it allocates `sectors * 2048` bytes (4,096 bytes for a 2,049-byte file), so allocation capacity can
exceed file length; passing a nonzero `size` sets only the `malloc()` capacity and never reduces the sector count read.

| Archive path | Record type | Contents |
| --- | --- | --- |
| `opening/logo.img` | `TexFile` | Two opening logo textures |
| `menu/texture.img` | `TexFile` | Menu UI textures |
| `menu/sphere.raw` | Raw pixels | 256×256 16-bit (`PSMCT16`, 131,072 bytes) showroom reflection image |
| `font.dat` | `FontFile` | Five-size bitmap font table and `TexFile` |
| `car.dat` | `CarModelArchive` | Six cars × three LOD pairs (`Mesh` + `TexFile`) |
| `seattle` | `CourseScene` | Course, sky, background, reflection-environment, and extra meshes + 256×256 reflection overlay |
| `oldcourse/seattle.crs` | `CourseData` | Start grid, sections, wall/surface lists, and camera shots |
| `oldcourse/seattle.ene` | `EnemyLines` | Seven AI path slots |
| `sound/se01.ins`, `sound/sys.ins` | `SoundInstBank` | Effect and system instrument banks |
| `sound/menu.ins`, `sound/menu.seq` | `SoundInstBank`, `SeqBank` | Menu music instruments and 16-track sequences |
| `sound/21201.es` and 5 more | `EngineSoundBank` | Engine RPM loop banks for the six car slots |
| `sound/21201_n0.es` and 5 more | `EngineSoundBank` | Exhaust RPM loop banks for the six car slots |

## Pointer relocation conventions

Three relocation mechanisms appear across loaded files:

- **Base-delta pointer patching (`RELOCATE` in `include/system/ee_scalar.h`):** `TexFile`, `FontFile`, `Mesh`, `CourseScene`,
  `CarModelFile`, `SoundInstBank`, `EngineSoundBank`, and `SeqBank` store a `base` address. On load, `delta = current - base`
  is added to every internal pointer and `base` is updated to `current`, making repeated calls idempotent. The
  outermost `CarModelArchive` header in `car.dat` updates its six child pointers without updating `g_carModels->base`.
- **Sequential walk without stored pointers (`relocateCourse()`):** `CourseData` packs sections, paired wall/surface
  lists, and `CameraShotList` back to back; `relocateCourse()` walks exact record lengths and writes live pointers into
  each section and shot slot.
- **Byte-offset conversion (`initializeEnemyLines()`):** `EnemyLines` stores byte offsets in `lines[0..6]` and a
  positive `version` field. On first use, `version` is negated to mark conversion, non-pit slots are converted to
  pointers, and their coordinates are negated (`x = -x`, `y = -y`, `heading += 2048`). `LINE_PIT_IN` and `LINE_PIT_STOP`
  hit `continue` before relocation or coordinate conversion ([findings.md](findings.md)).

## Texture banks: `TexFile`

Declared in `include/graphics/pglu_texture.h` and relocated by `pgluMapTexFile()` (`src/graphics/pgl/pglu_sprites.c`).

| Offset | Size (B) | Field | Meaning |
| --- | ---: | --- | --- |
| `+0` | 4 | `magic` | `"UTex"` |
| `+4` | 4 | `base` | Relocation base address |
| `+8` | 2 | `firstBlock` | Base GS memory block (1 block = 64 32-bit words) |
| `+10` | 2 | `blockCount` | Total GS block span occupied by all uploads |
| `+12` | 4 | `textureCount` | Number of 40-byte `TexImage` descriptors |
| `+16` | 4 | `unused` | Four bytes unread by `pgluMapTexFile()` |
| `+20` | 4 | `images` | Pointer to linked list of `TexUpload` headers |
| `+24` | `40 × N` | `textures[]` | `TexImage` register sets (`TEX0`, `TEX1`, `MIPTBP1`, `MIPTBP2`, `CLAMP`) |

Each `TexUpload` header occupies 16 bytes ahead of its raw pixel data:

| Offset | Size (B) | Field | Meaning |
| --- | ---: | --- | --- |
| `+0` | 4 | `nextOffset` | Byte stride to the next `TexUpload` header (`0` terminates the list without uploading) |
| `+4` | 2 | `block` | Destination GS block (64-word units) |
| `+6` | 2 | `stride` | Destination buffer width in 64-pixel units |
| `+8` | 2 | `format` | GS pixel storage format (e.g., `PGL_PSMCT32`, `PGL_PSMCT16`) |
| `+10` | 2 | `width` | Pixel width |
| `+12` | 2 | `height` | Pixel height |
| `+14` | 2 | `pad` | Alignment tail |

Worked remap example: calling `pgluRemapTextures(file, 0xd8000)` converts `0xd8000` words to block `0xd8000 >> 6 = 0x3600`,
computes `delta = 0x3600 - file->firstBlock`, updates `file->firstBlock`, adds `delta` to `TEX0` base-block bits `0..13`
in every `TexImage` and to `upload->block` in every `TexUpload` header. `MIPTBP1` and `MIPTBP2` block fields are not
adjusted.

## Models and scenes: `Mesh`, `CarModelArchive`, `CourseScene`

Declared in `include/graphics/mesh.h`, `include/graphics/pglu.h`, `include/graphics/pglu_texture.h`, and `include/graphics/car_model.h`.

- `Mesh` contains a `base` pointer, `parts[]` (`MeshPart`, 128 bytes each), and `materials[]` (`PgluMaterial`: four
  RGBA colour vectors, shininess, and optional highlight table pointer).
- Each `MeshPart` stores up to six `PgluTstripList` pointers (`MESH_SOLID`, `MESH_SOLID_DETAIL`, `MESH_BLENDED`,
  `MESH_REFLECTION`, `MESH_REFLECTION_LIGHT`, `MESH_OVERLAY`), a texture bank index, and eight 12-byte bounding-box
  corners (`MeshCorner`).
- Each `PgluTstripList` has a 16-byte header (`count`, `vertices`, `primitives`, `flags`) followed by 8-byte strip
  records (`data` pointer, `size` in quadwords, 16-bit `material` ID: bits `0..8` = 1-based texture index with `511`
  reserved for dynamic reflection, bits `9..15` = 1-based material index). Strip payloads are pre-packed VIF1/VU1
  unpack streams.
- `CarModelArchive` holds six `CarModelFile` entries, each containing three LOD pairs (`Mesh` + `TexFile`). Every car
  mesh orders parts as `(Body, Wheel, Shadow)`; `CarModel::drawWheel()` and `CarModel::drawShadow()` return immediately
  when `level >= 2`.
- `CourseScene` holds five mesh slots (`course`, `sky`, `background`, `environment`, `extra`), four `TexFile` pointers,
  and a pointer to a 256×256 `PSMCT16` reflection overlay (`reflectionImage`). `relocateCourseScene()` relocates `extra`
  and `drawCourseExtraMesh()` draws it, while `drawCourseScene()` and `RacePS2Festival::draw()` invoke only the sky,
  background, course, and environment helpers.

## Course geometry and AI paths: `CourseData` and `EnemyLines`

Declared in `include/race/course.h` and `include/ai/enemy_lines.h`. Course coordinates use metres with `+Y` up; simulation
converts `(x, y, z)` to `(x, -z, y)` in Q12 metres.

| `CourseData` offset | Size (B) | Field |
| --- | ---: | --- |
| `+8` | 4 | `cameraShots` pointer slot (populated by `relocateCourse()`) |
| `+92` | 4 | `startHeading` (radians) |
| `+96` | 288 | `startPositions[18]` (18 × 16-byte `CourseVector`) |
| `+384` | 4 | `length` (lap length in metres) |
| `+388` | 4 | `sectionCount` |
| `+448` | `64 × N` | `sections[]` (`CourseSection`) |

Immediately after `sections[sectionCount]`, `CourseData` stores `sectionCount` sequential `(CourseWallList, CourseSurface)`
pairs (two-point wall segments and surface triangles carrying `surface` on vertex 0 and `material` on vertex 1),
followed by `CameraShotList` containing fixed, mount, linear-path (`CameraPathPoint`, 16 bytes), and curved-path
(`CameraPathCurve`, 56 bytes) shots.

`EnemyLines` stores `version`, `lineCount`, and seven slot offsets (`LINE_ATTACK`, `LINE_LEFT`, `LINE_RIGHT`,
`LINE_PIT_IN`, `LINE_PIT_STOP`, `LINE_EMERGENCY`, and slot 6). Each `EnemyLinePoint` is 40 bytes holding world position,
heading, curve flag, and turn radius; `initializeEnemyLines()` populates section index, Q16 course distance, surface
height, slope pitch/roll, and surface/material attributes for non-pit lines while bypassing `LINE_PIT_IN` and
`LINE_PIT_STOP`.

## Sound banks and sequences

Declared in `include/sound/sound_driver.h`.

| Offset | Size (B) | Field | Meaning |
| --- | ---: | --- | --- |
| `+0` | 4 | `magic` | `"INST"` (`SoundInstBank`) or `"ENGN"` (`EngineSoundBank`) |
| `+4` | 4 | `base` | Relocation base address |
| `+8` | 4 | `headerSize` | Resident EE header size (only this prefix remains in EE RAM after upload) |
| `+12` | 4 | `sampleBase` | SPU2 RAM destination address |
| `+16` | 4 | `sampleSize` | ADPCM sample payload size in bytes |
| `+20` | 4 | `sampleData` | Pointer to ADPCM payload inside the loaded file |
| `+24` | varies | payload | `INST`: sample and program tables; `ENGN`: two `(count, samples)` RPM loop lists |

`SeqBank` begins with `"SEQG"`, `base`, and `count`, followed by 72-byte `SeqHeader` records (`volume`, `tempo` in
microseconds per 480-tick quarter note, and 16 track pointers). Track events store big-endian 7-bit VLQ delta times
after each command:

| Command byte | Arguments | Operation |
| --- | --- | --- |
| `0x80 | note` | velocity (1 B), duration (VLQ) | Start note |
| `0x40 | hi` | low byte (1 B) | Pitch bend (`((hi << 8) | lo) - 8192`) |
| `0x20 | n` | none | Start short loop (`n + 1` iterations) |
| `0x00` | none | End of track |
| `0x01` | count (1 B; `255` = infinite) | Start loop |
| `0x02` | none | End loop |
| `0x03` | program (1 B) | Select instrument program |
| `0x04` | volume (1 B) | Set track volume via `g_soundVolumeCurve` |
| `0x05` | pan (1 B) | Set track pan |
| `0x06` | tempo (3 B big-endian) | Set microseconds per quarter note |

## Movie streams: `.PSS`

`.PSS` files are MPEG-2 program streams demultiplexed by `sceMpegDemuxPssRing()` (`src/movie/tmpmpeg.cpp`,
`src/movie/movie_demux.c`) into video stream `(0, 0)` and optional private PCM stream `(2, 0)`.

| Buffer | Size (B) | Role |
| --- | ---: | --- |
| `ReadBuf` | 327,680 (`0x50000`) | Ring filled by 32-sector (`65,536`-byte) `sceCdStRead()` calls |
| `ViBuf` | 524,288 (`256 × 2,048`) | Compressed video ring fed to IPU via DMA channel 4 |
| `VoBuf` | 6,912,000 (`5 × 720 × 480 × 4`) | Five decoded RGBA32 pictures in column-major macroblock layout |
| `AudioDec` EE ring | 49,152 (`0xc000`) | Demultiplexed PCM ring after stripping 4-byte PES sub-headers |
| IOP audio ring | 24,576 (`0x6000`) | IOP SPU2 AutoDMA ring fed in 512-byte multiples |

Audio stream `(2, 0)` starts with a 40-byte `AudioHeader` (`include/movie/movie_decoder.h`): a 32-byte `"SShd"` chunk
(header size, type, sample rate, channels, interleave, start/end block) followed by an 8-byte `"SSbd"` chunk and total
PCM payload size. Raw PCM samples follow directly.

Decoded pictures in `VoBuf` are laid out as 16×16×4-byte (1,024-byte) RGBA macroblocks ordered column by column: for
720×480 video, 45 columns of 30 macroblocks each (1,350 blocks = 1,382,400 bytes per picture). Foreground
`displayMpegPath3` builds GIF DMA chains that transfer all 45×30 blocks (`makeDisplayTags()`); background
`displayMpegPath2` lets `MenuMovie::upload()` advance through all 45×30 blocks at 1,024-byte stride while uploading
only `40 × 14 = 560` blocks (573,440 bytes) for the 640×224 menu background.
