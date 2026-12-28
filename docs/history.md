# Executables and IOP drivers

*Gran Turismo 2000 (Japan) (Taikenban)* (`PAPX-90203`, February 2000) is a single-region Japanese PlayStation Festival
2000 demonstration disc with no North American or European release. The repository rebuilds two executables from that
disc — the Emotion Engine main program (`PAPX_902.03`) and Polyphony Digital's custom I/O Processor CD audio streaming
module (`CDSTREAM.IRX`) — from one source tree under separate pinned EE and IOP toolchains.

## Built executables on `PAPX-90203`

| Component | Disc path | Processor / format | Size (B) | Source units | Toolchain | SHA-256 |
| --- | --- | --- | ---: | ---: | --- | --- |
| `PAPX` | `PAPX_902.03` | Emotion Engine R5900 (`ELF32-LSB`, `EABI64`) | 737,888 | 259 | `ee-gcc 2.9-ee-990721` + `ee-as 2.9-ee-991111-01` | `c9d86b21f27bb9d3fe6ccec4d75c41a7b4300c6163a66116ec24c64aabbc4949` |
| `CDSTREAM` | `CDSTREAM.IRX` | I/O Processor R3000A (`ET_MIPS_IOP`, `o32`) | 5,945 | 1 | `iop-gcc 2.8.1` (`-O0 -G0 -fno-pic -msoft-float`) | `7331d5442d93c40f6b230c572cc7070d18bbd12b3ff5b2ec433b2011f375c917` |

## Disc IOP module inventory

During startup, `initializeIop()` (`src/app/main.cpp`) reboots the IOP with `IOPRP144.IMG;1` and loads six `.IRX`
modules through `loadIopModule()`:

| Load order | Disc module | Origin | Status in this tree |
| ---: | --- | --- | --- |
| 1 | `SIO2MAN.IRX` | Sony PS2 SDK 1.4.4 | External on retail disc |
| 2 | `PADMAN.IRX` | Sony PS2 SDK 1.4.4 | External on retail disc |
| 3 | `RSPU2DRV.IRX` | Sony PS2 SDK 1.4.4 | External on retail disc |
| 4 | `LIBSD.IRX` | Sony PS2 SDK 1.4.4 | External on retail disc |
| 5 | `SDRDRV.IRX` | Sony PS2 SDK 1.4.4 | External on retail disc |
| 6 | `CDSTREAM.IRX` | Polyphony Digital custom driver | Rebuilt byte-exact from `src/iop/cdstream/cdstream.c` |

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
[banks, sequencer, and stream](systems/banks-sequencer-and-stream.md) for how `PAPX_902.03` and `CDSTREAM.IRX` build
and interoperate.
