# IOP and RPC

The Emotion Engine and I/O Processor occupy disjoint address spaces linked by the Sub-bus Interface (SIF). On the EE
side, `src/sdk/libkernl/sif_dispatch.c`, `src/sdk/libkernl/sif_rpc.c`,
`src/sdk/libkernl/sif_command.c`, `src/sdk/libkernl/file_rpc.c`, `src/sdk/libkernl/kernel_io.c`, and `src/sdk/libkernl/kernel_runtime.c` implement
Sony SDK 1.4.4's SIF command, RPC, and file/heap bridges (`include/sdk/sif_internal.h`, `include/system/ee_kernel_calls.h`,
`src/lib/libkernl/sif_cache.s`).

## Hardware channels and cache rules

- **SIF0 (DMA channel 5, IOP to EE):** receives inbound command packets into `gSifCmdReceiveBuffer`, read through the
  uncached alias (`UNCACHED_ALIAS(addr)` = `addr | 0x20000000`) because IOP DMA bypasses the EE data cache.
- **SIF1 (DMA channel 6, EE to IOP):** sends outbound data payloads and command headers via `sceSifSetDma` /
  `isceSifSetDma`. Outbound command packets are always flushed from the EE data cache via `sceSifWriteBackDCache`;
  outbound data payloads flush when `SIF_CMDM_WBDC` is set.
- **Command tables:** `gSifCmdState` stores 32 system handler slots (`SIF_CMDI_SYSTEM` bit set) and an optional
  caller-supplied user table. `sceSifInitCmd()` registers `_change_addr` in system slot 0 and `_set_sreg` in slot 1,
  installs `dispatchSifCommand()` on DMAC channel 5, enables channel 5, and synchronizes with the IOP command buffer
  through `SIF_SMFLG` / `SIF_SMCOM` (or kernel register `SIF_KERNEL_IOP_BUFFER` if already initialized).
- **RPC packet pools:** `sceSifInitRpc()` wraps 32 outbound request packets (`gSifRpcPackets`, 64 bytes each), 32
  rotating reply slots (`gSifRpcReplies`), and 32 indexed reply slots (`gSifRpcIndexedReplies`) in uncached aliases and
  registers four system command handlers: `RPC_COMMAND_END` (`_request_end()`), `RPC_COMMAND_BIND` (`_request_bind()`),
  `RPC_COMMAND_CALL` (`_request_call()`), and `RPC_COMMAND_OTHER_DATA` (`_request_rdata()`).

```mermaid
sequenceDiagram
  participant Caller as EE Caller
  participant RPC as sceSifInitRpc / sceSifBindRpc
  participant CMD as sendSifCommand (SIF1)
  participant IOP as IOP SIF Handler
  participant ISR as dispatchSifCommand (SIF0 ch 5)

  Caller->>RPC: sceSifInitRpc(0) -> sceSifInitCmd()
  RPC->>CMD: register 4 RPC handlers + init packet
  Caller->>CMD: sendSifCommand(cmd, mode, pkt, pktSize, src, dst, size)
  Note over CMD: 16 <= pktSize <= 112; payload DMA first, then interrupt-bearing cmd DMA
  CMD->>IOP: DMA payload (if size > 0) + cmd header (SIF_DMA_ERT | SIF_DMA_INT_O)
  IOP-->>ISR: inbound SIF0 packet -> DMAC ch 5 interrupt
  ISR->>ISR: read psize, clear psize=0, copy ceil(psize/16) qwords to stack[7]
  ISR->>ISR: rearmSifDmaChain() -> dispatch system[0..31] or user handler
```

## Outbound vs inbound packet paths

Outgoing calls in `sendSifCommand()` and incoming interrupts in `dispatchSifCommand()` are independent asynchronous
flows; an inbound packet processed by `dispatchSifCommand()` need not correspond to the immediately preceding outbound
transfer.

- **Send validation and descriptor order:** `sendSifCommand()` rejects `packetSize < 16` or `packetSize > 112` by
  returning `0`. When `size > 0`, descriptor 0 transfers `(src -> dest, size)` with `mode = 0`, and descriptor 1
  transfers `(packet -> iopBuffer, packetSize)` with `SIF_DMA_ERT | SIF_DMA_INT_O`. Putting payload first ensures data
  has landed in IOP RAM before the command descriptor triggers the IOP interrupt.
- **Interrupt copy and rearm:** `dispatchSifCommand()` enables interrupts (`EI`), reads `n = header->psize` from the
  uncached receive buffer, returns `0` immediately when `n == 0`, clears `header->psize = 0`, copies `(n + 15) / 16`
  16-byte quadwords into a 7-quadword (112-byte) local stack buffer, rearms SIF0 via `rearmSifDmaChain`
  (`isceSifSetDChain`), and invokes the selected system or user callback. No inbound size check bounds `n` against the
  7-quadword stack buffer; the 16..112 guard exists only on the EE send path.

### Worked boundary trace

1. **Send with payload:** sending a 64-byte `SifRpcPacket` plus 512 bytes of data sets `count = 2` (descriptor 0: 512 B
   data; descriptor 1: 64 B command with `SIF_DMA_ERT | SIF_DMA_INT_O`).
2. **Send size bounds:** `packetSize = 16` and `packetSize = 112` pass validation and submit DMA; `packetSize = 15` and
   `packetSize = 113` return `0` without flushing cache or queuing DMA.
3. **Receive copy count:** receiving a 64-byte packet copies `(64 + 15) / 16 = 4` quadwords before rearming the chain;
   a receive header with `psize == 0` returns `0` without rearming or dispatching.

## Kernel services and file RPC

`src/sdk/libkernl/file_rpc.c` layers `sceOpen()`, `sceClose()`, `sceRead()`, `sceWrite()`, `sceLseek()`, `sceSifLoadModule()`,
`sceSifRebootIop()`, `sceSifSyncIop()`, `sceSifInitIopHeap()`, `sceSifAllocIopHeap()`, and `sceSifFreeIopHeap()` atop
`sceSifBindRpc()` and `sceSifCallRpc()` using typed request packets (`FileOpenRequest`, `FileSeekRequest`,
`FileReadRequest`, `FileWriteRequest`, `LoadFilePathRequest`, `IopMemoryRequest`). `src/sdk/libkernl/kernel_io.c` provides
`sbrk()` (advancing the heap pointer against the EE stack base under `DI`/`EI`) and D-cache writeback loops using
`eeReadDCacheTagWay0()`/`eeWritebackDCacheWay0()` and way-1 equivalents. `src/sdk/libkernl/sif_command.c` hosts diagnostic
`_printf()` separate from both `newlib`'s `printf()` and `pdistd::formatToTarget()`.

Proof: `src/sdk/libkernl/sif_dispatch.c`, `sceSifInitCmd()`, `sendSifCommand()`, `dispatchSifCommand()`; `src/sdk/libkernl/sif_rpc.c`, `sceSifInitRpc()`, `sceSifBindRpc()`, `sceSifCallRpc()`, `sceSifGetOtherData()`, `_request_end()`; `src/sdk/libkernl/file_rpc.c`, `sceSifLoadModule()`, `sceSifRebootIop()`; `src/sdk/libkernl/kernel_io.c`, `sbrk()`; `src/lib/libkernl/sif_cache.s`, `sceSifWriteBackDCache`; `include/sdk/sif_internal.h`, `include/system/ee_kernel_calls.h`.
