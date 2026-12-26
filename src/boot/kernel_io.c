#include <stddef.h>
#include <sys/stat.h>
#include "ee_kernel_calls.h"
#include "ee_cpu.h"
#include "ee_hw_regs.h"
#include "sif_internal.h"

/* What newlib expects of an operating system. */

enum { ERROR_IO = 5, ERROR_NO_MEMORY = 12 };

extern char *gHeapBreak;
extern void print(const char *);

int close(void)
{
    return -1;
}

int ioctl(void)
{
    return -1;
}

int lseek(void)
{
    return -1;
}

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

int isatty(void)
{
    return 1;
}

int fstat(int fd, struct stat *st)
{
    st->st_mode = S_IFCHR;
    st->st_blksize = 0;
    return 0;
}

int getpid(void)
{
    return 1;
}

int kill(int pid, int signal)
{
    if (pid == 1)
        Exit(signal);
    return 0;
}

int stat(const char *path, struct stat *st)
{
    *__errno() = ERROR_IO;
    return -1;
}

int unlink(void)
{
    *__errno() = ERROR_IO;
    return -1;
}

/* Eight hexadecimal digits. */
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

/* What the start-up code of libgloss wants to know about the machine, in bytes. */
struct MemorySizes {
    unsigned int memory, instructionCache, dataCache;
};

/* Nothing calls it here. */
void get_mem_info(struct MemorySizes *sizes)
{
    sizes->memory = 0x200000;
    sizes->instructionCache = 0;
    sizes->dataCache = 0;
}

static inline unsigned int suspend_interrupts(void)
{
    unsigned int status = eeReadStatus();
    status &= EE_STATUS_INTERRUPTS;
    if (status) {
        DI();
    }
    return status;
}

static inline void restore_interrupts(unsigned int enabled)
{
    eeSyncLoad();
    if (enabled) {
        EI();
    }
}

void _sceSDC(unsigned int start, unsigned int end)
{
    int index;
    unsigned int tag, address;

    /* Test both ways at each data cache index. */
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

void SyncDCache(void *start, void *end)
{
    unsigned int enabled = suspend_interrupts();

    _sceSDC((unsigned int)start & ~31U, (unsigned int)end & ~31U);
    if (enabled)
        EI();
}

void iSyncDCache(void *start, void *end)
{
    _sceSDC((unsigned int)start & ~31U, (unsigned int)end & ~31U);
}

int DisableIntc(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _DisableIntc(channel);
    restore_interrupts(enabled);
    return result;
}

int EnableIntc(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _EnableIntc(channel);
    restore_interrupts(enabled);
    return result;
}

int DisableDmac(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _DisableDmac(channel);
    restore_interrupts(enabled);
    return result;
}

int EnableDmac(int channel)
{
    unsigned int enabled = suspend_interrupts();
    int result = _EnableDmac(channel);
    restore_interrupts(enabled);
    return result;
}

int SetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void *), void *arg)
{
    unsigned int enabled = suspend_interrupts();
    int result = _SetAlarm(ticks, handler, arg);
    restore_interrupts(enabled);
    return result;
}

int ReleaseAlarm(int id)
{
    unsigned int enabled = suspend_interrupts();
    int result = _ReleaseAlarm(id);
    restore_interrupts(enabled);
    return result;
}

int iEnableIntc(int channel)
{
    int result = _iEnableIntc(channel);
    eeSyncLoad();
    return result;
}

int iDisableIntc(int channel)
{
    int result = _iDisableIntc(channel);
    eeSyncLoad();
    return result;
}

int iEnableDmac(int channel)
{
    int result = _iEnableDmac(channel);
    eeSyncLoad();
    return result;
}

int iDisableDmac(int channel)
{
    int result = _iDisableDmac(channel);
    eeSyncLoad();
    return result;
}

int iSetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void *), void *arg)
{
    int result = _iSetAlarm(ticks, handler, arg);
    eeSyncLoad();
    return result;
}

int iReleaseAlarm(int id)
{
    int result = _iReleaseAlarm(id);
    eeSyncLoad();
    return result;
}

/* The console of the debugging host, a protocol on top of DECI2. */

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

extern struct TtyRing gTtyReadRing;
extern struct TtyState gTtyState;
extern char gTtyWriteBuffer[TTY_PACKET_SIZE];
extern char gTtyReadBuffer[TTY_PACKET_SIZE];

extern int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)(int, int, void *));
extern int sceDeci2ReqSend(int, char);
extern void sceDeci2Poll(int);
extern int sceDeci2ExRecv(int, void *, unsigned short);
extern int sceDeci2ExSend(int, void *, unsigned short);

struct TtyRing *QueueInit(int capacity)
{
    struct TtyRing *ring = &gTtyReadRing;

    ring->capacity = capacity;
    ring->count = 0;
    ring->head = ring->tail = ring->data;
    return ring;
}

void QueuePeekWriteDone(struct TtyRing *ring)
{
    ring->count++;
    if (++ring->tail == ring->data + ring->capacity)
        ring->tail = ring->data;
}

void QueuePeekReadDone(struct TtyRing *ring)
{
    ring->count--;
    if (++ring->head == ring->data + ring->capacity)
        ring->head = ring->data;
}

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

/* Sends one packet and waits for it. Returns how many characters went into it. */
int sceTtyWrite(const char *src, int len)
{
    struct TtyPacket *packet;
    char *dst;
    int consumed = 0;
    int size = 0;

    if (gTtyState.busy)
        return -1;
    DI();
    gTtyState.busy = 1;
    gTtyState.writePosition = UNCACHED_ALIAS(gTtyWriteBuffer);
    packet = (struct TtyPacket *)gTtyState.writePosition;
    dst = packet->text;
    while (len--) {
        if (*src == '\n') {
            *dst++ = '\r';
            if (++size >= TTY_TEXT_SIZE)
                break;
        }
        *dst++ = *src++;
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

/* Waits for a whole line, or for as many characters as fit. */
int sceTtyRead(char *dst, int length)
{
    int i;

    for (i = 0; i < length; ++i) {
        while (!gTtyState.ring->count)
            ;
        dst[i] = *gTtyState.ring->head;
        QueuePeekReadDone(gTtyState.ring);
        if (dst[i] == '\n' || dst[i] == '\r')
            return i + 1;
    }
    return i;
}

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
