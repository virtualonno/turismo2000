/* libkernl/newlib I/O shims, heap growth, cache control, and TTY transport. */
#include <stddef.h>
#include <sys/stat.h>
#include "ee_kernel_calls.h"
#include "ee_cpu.h"
#include "ee_hw_regs.h"
#include "sif_internal.h"

enum { ERROR_IO = 5, ERROR_NO_MEMORY = 12 };

char *gHeapBreak = _end;

/* Reject close requests in the console-only runtime. */
int close(void)
{
    return -1;
}

/* Reject ioctl requests in the console-only runtime. */
int ioctl(void)
{
    return -1;
}

/* Reject file seeks in the console-only runtime. */
int lseek(void)
{
    return -1;
}

/* Grow the process heap within the kernel heap boundary. */
void *sbrk(ptrdiff_t increment)
{
    unsigned int enabled;
    char *next, *old;

    enabled = eeReadStatus();
    enabled &= EE_STATUS_INTERRUPTS;
    if (enabled)
        DI();
    next = gHeapBreak + increment;

    if (next > (char *)EndOfHeap()) {
        *__errno() = ERROR_NO_MEMORY;
        EI();                           /* even if they were off before */
        return (void *)-1;
    }
    old = gHeapBreak;
    gHeapBreak = next;
    if (enabled)
        EI();
    return old;
}

/* Report every descriptor as a terminal. */
int isatty(int fd)
{
    return 1;
}

/* Describe a descriptor as a character device. */
int fstat(int fd, struct stat *st)
{
    st->st_mode = S_IFCHR;
    st->st_blksize = 0;
    return 0;
}

/* Return the runtime's fixed process identifier. */
int getpid(void)
{
    return 1;
}

/* Exit the process for pid one and ignore other signals. */
int kill(int pid, int signal)
{
    if (pid == 1)
        Exit(signal);
    return 0;
}

/* Reject filesystem stat requests with EIO. */
int stat(const char *path, struct stat *st)
{
    *__errno() = ERROR_IO;
    return -1;
}

/* Reject filesystem unlink requests with EIO. */
int unlink(void)
{
    *__errno() = ERROR_IO;
    return -1;
}

/* Print an unsigned value as eight lowercase hexadecimal digits. */
void putnum(unsigned int value)
{
    char buffer[9];
    char *p = buffer;
    int i, digit;

    for (i = 7; i >= 0; --i) {
        digit = (value >> (i * 4)) & 15;
        if (digit < 10)
            digit += '0';
        else
            digit += 'a' - 10;
        *p++ = digit;
    }
    *p = 0;
    print(buffer);
}

struct MemorySizes {
    unsigned int memory, instructionCache, dataCache;
};

/* Return the fixed memory and cache sizes expected by libgloss. */
void get_mem_info(struct MemorySizes *sizes)
{
    sizes->memory = 0x200000;
    sizes->instructionCache = 0;
    sizes->dataCache = 0;
}

/* Capture interrupt enable state and disable interrupts when enabled. */
static inline unsigned int suspend_interrupts(void)
{
    unsigned int status = eeReadStatus();
    status &= EE_STATUS_INTERRUPTS;
    if (status) {
        DI();
    }
    return status;
}

/* Restore interrupts after synchronizing the prior status load. */
static inline void restore_interrupts(unsigned int enabled)
{
    eeSyncLoad();
    if (enabled) {
        EI();
    }
}

/* Write back both data-cache ways for lines in an address range. */
void _sceSDC(unsigned int start, unsigned int end)
{
    int index;
    unsigned int tag, address;

    for (index = 0; index < 4096; index += 64) {
        tag = eeReadDCacheTagWay0(index);
        address = (tag & 0xfffff000) + index;
        if (address >= start && address <= end)
            eeWritebackDCacheWay0(index);

        tag = eeReadDCacheTagWay1(index);
        address = (tag & 0xfffff000) + index;
        if (address >= start && address <= end)
            eeWritebackDCacheWay1(index);
        eeSyncLoadMemory();
    }
}

/* Synchronize the data cache range with interrupts protected. */
void SyncDCache(void *start, void *end)
{
    unsigned int enabled = suspend_interrupts();

    _sceSDC((unsigned int)start & ~31U, (unsigned int)end & ~31U);
    if (enabled)
        EI();
}

/* Synchronize the data cache range without changing interrupt state. */
void iSyncDCache(void *start, void *end)
{
    _sceSDC((unsigned int)start & ~31U, (unsigned int)end & ~31U);
}

/* Disable an interrupt channel while preserving interrupt state. */
int DisableIntc(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _DisableIntc(channel);
    restore_interrupts(enabled);
    return result;
}

/* Enable an interrupt channel while preserving interrupt state. */
int EnableIntc(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _EnableIntc(channel);
    restore_interrupts(enabled);
    return result;
}

/* Disable a DMA channel while preserving interrupt state. */
int DisableDmac(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _DisableDmac(channel);
    restore_interrupts(enabled);
    return result;
}

/* Enable a DMA channel while preserving interrupt state. */
int EnableDmac(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _EnableDmac(channel);
    restore_interrupts(enabled);
    return result;
}

/* Set an alarm while preserving interrupt state. */
int SetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void *), void *arg)
{
    unsigned int enabled = suspend_interrupts();
    int result = _SetAlarm(ticks, handler, arg);
    restore_interrupts(enabled);
    return result;
}

/* Release an alarm while preserving interrupt state. */
int ReleaseAlarm(int id)
{
    unsigned int enabled = suspend_interrupts();
    int result = _ReleaseAlarm(id);
    restore_interrupts(enabled);
    return result;
}

/* Enable an interrupt channel from interrupt context. */
int iEnableIntc(int channel)
{
    int result = _iEnableIntc(channel);
    eeSyncLoad();
    return result;
}

/* Disable an interrupt channel from interrupt context. */
int iDisableIntc(int channel)
{
    int result = _iDisableIntc(channel);
    eeSyncLoad();
    return result;
}

/* Enable a DMA channel from interrupt context. */
int iEnableDmac(int channel)
{
    int result = _iEnableDmac(channel);
    eeSyncLoad();
    return result;
}

/* Disable a DMA channel from interrupt context. */
int iDisableDmac(int channel)
{
    int result = _iDisableDmac(channel);
    eeSyncLoad();
    return result;
}

/* Set an alarm from interrupt context. */
int iSetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void *), void *arg)
{
    int result = _iSetAlarm(ticks, handler, arg);
    eeSyncLoad();
    return result;
}

/* Release an alarm from interrupt context. */
int iReleaseAlarm(int id)
{
    int result = _iReleaseAlarm(id);
    eeSyncLoad();
    return result;
}

enum {
    TTY_PROTOCOL = 0x210,
    TTY_TEXT_SIZE = 256,                /* of a packet to send, and of the ring */
    TTY_PACKET_SIZE = 320
};

/* What the DECI2 driver reports to the handler of a protocol. */
enum {
    DECI2_EVENT_READ = 1,
    DECI2_EVENT_READ_DONE,
    DECI2_EVENT_WRITE,
    DECI2_EVENT_WRITE_DONE
};

struct TtyPacket {
    unsigned short length;              /* with these 12 bytes */
    unsigned short reserved;
    unsigned short protocol;
    char source, dest;
    unsigned int flags;
    char text[TTY_PACKET_SIZE - 12];
};

/* Text that has arrived and waits for sceTtyRead. */
struct TtyRing {
    int capacity;
    volatile int count;
    char *head, *tail;
    char data[TTY_TEXT_SIZE];
};

struct TtyState {
    volatile int socket;
    volatile int wlen;                  /* left to send, to receive */
    volatile int rlen;
    volatile int busy;                  /* a packet is on its way out */
    char *writePosition;
    char *readBuffer;
    struct TtyRing *ring;
};

static struct TtyRing gTtyReadRing __attribute__((aligned(64)));
static struct TtyState gTtyState;
static char gTtyWriteBuffer[TTY_PACKET_SIZE] __attribute__((aligned(64)));
static char gTtyReadBuffer[TTY_PACKET_SIZE] __attribute__((aligned(64)));

/* Initialize the global TTY receive ring with a requested capacity. */
struct TtyRing *QueueInit(int capacity)
{
    struct TtyRing *ring = &gTtyReadRing;

    ring->capacity = capacity;
    ring->count = 0;
    ring->head = ring->tail = ring->data;
    return ring;
}

/* Commit one byte written at the TTY ring tail. */
void QueuePeekWriteDone(struct TtyRing *ring)
{
    ring->count++;
    if (++ring->tail == ring->data + ring->capacity)
        ring->tail = ring->data;
}

/* Commit one byte read from the TTY ring head. */
void QueuePeekReadDone(struct TtyRing *ring)
{
    ring->count--;
    if (++ring->head == ring->data + ring->capacity)
        ring->head = ring->data;
}

/* Process DECI2 read and write events for the debugging TTY. */
void sceTtyHandler(int event, int count, struct TtyState *ti)
{
    int sent;
    struct TtyPacket *packet;

    switch (event) {
    case DECI2_EVENT_READ:
    case DECI2_EVENT_READ_DONE:
        if (count) {
            if (ti->rlen + count > (unsigned int)TTY_PACKET_SIZE)
                kprintf("TTY: packet size larger than expect\n");
            count = sceDeci2ExRecv(ti->socket, &ti->readBuffer[ti->rlen], count);
            if (count < 0)
                kprintf("TTY: receive error");
            ti->rlen += count;
        } else {
            packet = (struct TtyPacket *)ti->readBuffer;
            for (count = 12; count < packet->length; count++) {
                *ti->ring->tail = ti->readBuffer[count];
                QueuePeekWriteDone(ti->ring);
            }
            ti->rlen = 0;
        }
        break;
    case DECI2_EVENT_WRITE:
        sent = sceDeci2ExSend(ti->socket, ti->writePosition, ti->wlen);
        if (sent < 0) {
            kprintf("TTY: send err %d\n", sent);
            ti->busy = 0;
        } else {
            ti->writePosition += sent;
            ti->wlen -= sent;
        }
        break;
    case DECI2_EVENT_WRITE_DONE:
        if (ti->wlen)
            kprintf("TTY: err ti->wlen=%08x\n", ti->wlen);
        ti->busy = 0;
        break;
    }
}

/* Send a newline-normalized packet through the debugging TTY. */
int sceTtyWrite(const char *src, int len)
{
    struct TtyPacket *packet;
    char *destination;
    int consumed = 0;
    int size = 0;

    if (gTtyState.busy)
        return -1;
    DI();
    gTtyState.busy = 1;
    gTtyState.writePosition = UNCACHED_ALIAS(gTtyWriteBuffer);
    packet = (struct TtyPacket *)gTtyState.writePosition;
    destination = packet->text;
    while (len--) {
        if (*src == '\n') {
            *destination++ = '\r';
            if (++size >= TTY_TEXT_SIZE)
                break;
        }
        *destination++ = *src++;
        consumed++;
        if (++size >= TTY_TEXT_SIZE)
            break;
    }
    gTtyState.wlen = size + 12;
    packet->length = gTtyState.wlen;
    if (sceDeci2ReqSend(gTtyState.socket, packet->dest) < 0) {
        gTtyState.busy = 0;
        EI();
        return -1;
    }
    while (gTtyState.busy)
        sceDeci2Poll(gTtyState.socket);
    EI();
    return consumed;
}

/* Read TTY ring bytes until a line ending or the buffer limit. */
int sceTtyRead(char *destination, int length)
{
    int i;

    for (i = 0; i < length; ++i) {
        while (!gTtyState.ring->count)
            ;
        destination[i] = *gTtyState.ring->head;
        QueuePeekReadDone(gTtyState.ring);
        if (destination[i] == '\n' || destination[i] == '\r')
            return i + 1;
    }
    return i;
}

/* Open and initialize the DECI2 debugging TTY and receive ring. */
int sceTtyInit(void)
{
    struct TtyPacket *packet;

    FlushCache(0);
    gTtyState.socket = sceDeci2Open(TTY_PROTOCOL, &gTtyState,
                                    (void (*)(int, int, void *))sceTtyHandler);
    if (gTtyState.socket < 0)
        return 0;
    gTtyState.busy = 0;
    gTtyState.wlen = 0;
    gTtyState.rlen = 0;
    gTtyState.readBuffer = UNCACHED_ALIAS(gTtyReadBuffer);
    gTtyState.writePosition = UNCACHED_ALIAS(gTtyWriteBuffer);
    packet = (struct TtyPacket *)gTtyState.writePosition;
    packet->protocol = TTY_PROTOCOL;
    packet->source = 'E';
    packet->dest = 'H';
    packet->reserved = 0;
    packet->flags = 0;
    gTtyState.ring = QueueInit(TTY_TEXT_SIZE);
    return 1;
}
