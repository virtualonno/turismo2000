# Executables and IOP drivers

*Gran Turismo 2000 (Japan) (Taikenban)* (`PAPX-90203`, February 2000) is a single-region Japanese PlayStation Festival
2000 demonstration disc with no North American or European release. The repository rebuilds all seven executables on
that disc — the Emotion Engine main program (`PAPX_902.03`), Polyphony Digital's custom I/O Processor CD audio
streaming module (`CDSTREAM.IRX`), and all five Sony SDK 1.4.4 IOP drivers (`SIO2MAN.IRX`, `PADMAN.IRX`, `LIBSD.IRX`,
`SDRDRV.IRX`, and `RSPU2DRV.IRX`) — from one source tree under separate pinned EE and IOP toolchains.

## Built executables on `PAPX-90203`

| Component | Disc path | Processor / format | Size (B) | Source units | Routines | Toolchain | SHA-256 |
| --- | --- | --- | ---: | ---: | ---: | --- | --- |
| `PAPX` | `PAPX_902.03` | Emotion Engine R5900 (`ELF32-LSB`, `EABI64`) | 737,888 | 259 | 2,269 | `ee-gcc 2.9-ee-990721` + `ee-as 2.9-ee-991111-01` | `c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949` |
| `CDSTREAM` | `CDSTREAM.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 5,945 | 1 | 9 | `iop-gcc 2.8.1` (`-O0 -G0 -fno-pic -msoft-float`) | `7331d5442d93c40f6b230c572cc7070d18bbd12b3ff5b2ec433b2011f375c917` |
| `SIO2MAN` | `SIO2MAN.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 8,317 | 1 | 44 | `iop-gcc 2.8.1` (`-O2 -g -G0 -fno-pic -mhard-float`) | `20817a0c28152d0339eb1ba9e6fefc369c8a1933ec57dfae27bf8cdfaf86ea72` |
| `LIBSD` | `LIBSD.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 23,037 | 17 | 54 | `iop-gcc 2.8.1` (`-O2 -G0 -fno-pic -mhard-float`) | `9a2a3e969541cb38c60ab0c92a407e78528e214d26cb4d8fad76abc2a624c8b4` |
| `PADMAN` | `PADMAN.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 39,429 | 14 | 191 | `iop-gcc 2.8.1` (`-O2 -g -G0 -fno-pic -mhard-float`) | `26994f512c4d4cd5e458a4d15dd672191ccc5f4735ead5891542252a3de72eb3` |
| `SDRDRV` | `SDRDRV.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 6,201 | 4 | 8 | `iop-gcc 2.8.1` (`-O0 -G0 -fno-pic -mhard-float`) | `6c43b8eaf0dcb706847968b8200aeda4e71dc38ae56f91e9b36498c1ba69695d` |
| `RSPU2DRV` | `RSPU2DRV.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 133,261 | 201 | 370 | `iop-gcc 2.8.1` (`-O0`/`-O2 -G0 -fno-pic -mhard-float`) | `774bcaf9bc6cca6712310363a7de63be31eed1ef120cb1a8ebc9e88aaebd58f2` |

## Disc IOP module inventory

During startup, `initializeIop()` (`src/app/main.cpp`) reboots the IOP with `IOPRP144.IMG;1` (the external Sony ROM
replacement image) and loads all six `.IRX` modules through `loadIopModule()`. Every `.IRX` module is rebuilt
byte-exact from pure C source under `src/iop/` with clean-room headers under `include/iop/` and zero assembly units:

| Load order | Disc module | Origin | Source tree | Exports / imports / relocs | Sections (`.text` / `.rodata` / `.data` / `.sbss` / `.bss`) |
| ---: | --- | --- | --- | --- | --- |
| 1 | `SIO2MAN.IRX` | Sony PS2 SDK 1.4.4 | `src/iop/sdk/sio2man/` (1 C unit) | 1 export (`sio2man`), 5 imports, 358 relocs | 4,352 / 192 / 160 / 0 / 32 B |
| 2 | `PADMAN.IRX` | Sony PS2 SDK 1.4.4 | `src/iop/sdk/padman/` (14 C units) | 1 export (`padman`), 9 imports, 1,267 relocs | 27,968 / 544 / 32 / 0 / 9,376 B |
| 3 | `RSPU2DRV.IRX` | Sony PS2 SDK 1.4.4 | `src/iop/sdk/{rspu2drv,libsnd2,libspu2}/` (201 C units) | 0 exports, 8 imports, 4,966 relocs | 87,792 / 1,888 / 3,056 / 110 / 12,836 B |
| 4 | `LIBSD.IRX` | Sony PS2 SDK 1.4.4 | `src/iop/sdk/libsd/` (17 C units) | 1 export (`libsd`), 4 imports, 686 relocs | 14,016 / 496 / 2,272 / 0 / 76 B |
| 5 | `SDRDRV.IRX` | Sony PS2 SDK 1.4.4 | `src/iop/sdk/sdrdrv/` (4 C units) | 0 exports, 7 imports, 206 relocs | 3,568 / 192 / 48 / 8 / 200 B |
| 6 | `CDSTREAM.IRX` | Polyphony Digital custom driver | `src/iop/cdstream/` (1 C unit) | 0 exports, 9 imports, 246 relocs | 3,264 / 0 / 128 / 0 / 528 B |

### Sony SDK 1.4.4 IOP drivers

- **`SIO2MAN.IRX` (`sio2man` v1.02):** arbitrates hardware SIO2 serial transfers, DMA channels, interrupts, and multitap
  slot callbacks for pad and memory-card clients via 59 exported ordinals (`src/iop/sdk/sio2man/sio2man.c`).
- **`PADMAN.IRX` (`padman` v1.04):** runs the VBlank-synchronized controller state machine across ten device protocol
  modules (digital, analog, DualShock 2 config, mouse, neGcon, joystick, Konami gun, GunCon, Jogcon, probe) and two
  SIF RPC server threads (`src/iop/sdk/padman/`).
- **`LIBSD.IRX` (`Sound_Device_Library` v1.04):** exposes the 26-entry SPU2 low-level hardware abstraction (`sceSdInit`,
  voice/core parameters, reverb presets and work-area clearing, batch commands, voice/block AutoDMA transfers, and DMA
  and SPU2 IRQ callbacks; `src/iop/sdk/libsd/`).
- **`SDRDRV.IRX` (`sdr_driver` v1.04):** thin SIF RPC server wrapping `libsd` commands (`rSdInit` through
  `rSdClearEffectWorkArea`) and an async callback thread (`src/iop/sdk/sdrdrv/`).
- **`RSPU2DRV.IRX` (`rspu2_driver` v1.01):** combines the remote SPU2 SIF RPC front end (`src/iop/sdk/rspu2drv/`), the
  PS1-lineage SEQ/VAB sequencer and voice allocator (`src/iop/sdk/libsnd2/`, 125 C units), and the dual-core SPU2
  driver (`src/iop/sdk/libspu2/`, 73 C units). Both `SDRDRV.IRX` and `RSPU2DRV.IRX` route small `SHN_COMMON` symbols
  (`<= 8` bytes) into `.sbss` and span `.iopmod` BSS size across the alignment gap between `.sbss` and 16-byte-aligned
  `.bss`.

## `CDSTREAM.IRX` structure and EE–IOP RPC contract

`CDSTREAM.IRX` (`src/iop/cdstream/cdstream.c` with clean-room IOP headers under `include/iop/`) is an unoptimized
(`-O0`) MIPS I R3000A relocatable IRX module (`e_type = 0xff80`, `e_flags = 0x1`, 246 relocations, 0 export tables, 9
Sony IOP import tables spanning 24 imported functions across `libsd`, `cdvdman`, `sysmem`, `intrman`, `loadcore`,
`sifcmd`, `sifman`, `sysclib`, and `thbase`).

| Section | Size (B) | Role |
| --- | ---: | --- |
| `.iopmod` | 27 | Unnamed module header (`v0x0000`, `entry = 0x0`, `gp = 0x8d30`) |
| `.text` | 3,264 | 9 C functions (`0x0000`–`0x0ae0`) followed by 9 Sony import stub tables (`0x0ae0`–`0x0cc0`) |
| `.data` | 128 | RPC return word, stream state flags, `g_cbClient`, `g_cdReadMode`, `g_cdFile`, thread IDs, buffer pointer |
| `.bss` | 528 | 512-byte `g_rpcBuffer[128]`, `g_startLsn`, and `g_totalSectors` |

The EE client (`src/sdk/libsdr/sound_rpc.c`, `src/sdk/libsdr/sound_command.c`, and `src/app/sound_banks.cpp`) binds SIF
RPC server `0x32303030` (`CD_STREAM_SERVER`) and registers optional EE callback server `0x30303032`
(`CD_STREAM_CALLBACK_SERVER`):

| Command | Name | IOP behaviour (`cdStreamRpcDispatch()`) |
| ---: | --- | --- |
| `0x1000` | `CD_STREAM_RESET` | Initializes `libsd` and `cdvdman`, enables DMA4/DMA7/SPU interrupts, installs `cdStreamSdTransCallback()` and `cdStreamCdCallback()`, and configures 2048-byte nominal-speed CD reads. |
| `0x1004` | `CD_STREAM_SET_OUTPUT_VOLUME` | Sets SPU2 master output left/right volume (`SD_P_MVOLL`, `SD_P_MVOLR`). |
| `0x1005` | `CD_STREAM_SET_VOLUME` | Sets SPU2 block-transfer input left/right volume (`SD_P_BVOLL`, `SD_P_BVOLR`). |
| `0x1006` | `CD_STREAM_SET_BUFFER_SIZE` | Allocates the IOP streaming ring buffer via `AllocSysMemory`, zeroes it, and starts looping SPU2 AutoDMA block transfer (`sceSdBlockTrans`). |
| `0x1009` | `CD_STREAM_OPEN` | Stores `g_totalSectors = byteLength / 2048`, `g_startLsn`, and `g_halfBufferSectors = g_bufferSize / 4096`. |
| `0x1010` | `CD_STREAM_PLAY` | Sets `g_playing = 1` so `cdStreamReadThread()` refills alternating halves on each SPU2 DMA callback wakeup. |
| `0x1011` | `CD_STREAM_STOP` | Clears `g_playing` and resets `g_sectorOffset = 0`. |
| `0x1012` | `CD_STREAM_PAUSE` | Clears `g_playing` while preserving `g_sectorOffset`. |
| `0x2000` | `CD_STREAM_START_CALLBACKS` | Spawns `cdStreamCallbackThread()` to bind EE callback server `0x30303032` and forward notifications triggered by `cdStreamNotifyCallback()`. |

See [program-map.md](program-map.md), [building.md](building.md), and
[banks, sequencer, and stream](systems/banks-sequencer-and-stream.md) for how `PAPX_902.03` and the six `.IRX` modules
build and interoperate.
