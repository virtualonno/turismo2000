#include <sifdev.h>
#include "c_library.h"
#include "ee_kernel_calls.h"
#include "sif_internal.h"

/* The services on the IOP and their commands. */
enum { FILE_SERVICE = 0x80000001, FILE_OPEN = 0, FILE_CLOSE, FILE_READ, FILE_WRITE, FILE_LSEEK };
enum { IOP_HEAP_SERVICE = 0x80000003, IOP_HEAP_ALLOC = 1, IOP_HEAP_FREE, IOP_HEAP_LOAD };
enum {
    LOAD_FILE_SERVICE = 0x80000006,
    LOAD_FILE_MODULE = 0, LOAD_FILE_ELF, LOAD_FILE_SET_ADDR, LOAD_FILE_GET_ADDR
};

enum {
    LOAD_FILE_BIND_FAILED = -0x10000,
    LOAD_FILE_CALL_FAILED = -0x10001,
    LOAD_FILE_BAD_TYPE = -0x10002,
    LOAD_FILE_NOT_LOADED = -0x10003
};

#define FILE_SLOT_COUNT  16
#define FILE_SLOT_IN_USE 0x10000000

struct FileSlot {
    int fd;                             /* of the IOP */
    int flags;
    int unused8[2];
};

struct FileOpenRequest {
    int flags;
    char path[1024];
};

struct FileSeekRequest {
    int fd, offset, whence;
};

struct FileReadRequest {
    int fd;
    unsigned int buf;
    int nbyte;
    unsigned int edges;                 /* where the IOP puts a struct FileReadEdges */
};

struct FileWriteRequest {
    int fd;
    unsigned int buf;
    int nbyte, prefix;
    char data[16];                      /* the bytes before the aligned part */
};

union FileRpcRequest {
    int fd;                             /* all of a request to close */
    struct FileOpenRequest open;
    struct FileSeekRequest seek;
    struct FileReadRequest read;
    struct FileWriteRequest write;
};

/* The IOP can only send whole 16-byte lines. The rest of a read comes here. */
struct FileReadEdges {
    int startSize, endSize;
    unsigned char *start, *end;
    unsigned char startData[16], endData[16];
};

union IopValue {
    unsigned char byte;
    unsigned short half;
    unsigned int word;
};

struct LoadFilePathRequest {
    int arglen, unused4;
    char path[252], args[252];          /* module arguments, or ELF section name */
};

struct IopMemoryRequest {
    unsigned int address;
    int width;
    union IopValue data;
    unsigned char unused12[20];
};

/* Requests to load a file, and the answers. */
union LoadFilePacket {
    struct LoadFilePathRequest file;
    struct IopMemoryRequest memory;
    int moduleResult;
    sceExecData exec;
    union IopValue value;
};

struct IopHeapLoadRequest {
    unsigned int addr;
    char path[252];
};

/* A command packet for the IOP before it has started a new image. */
struct IopResetPacket {
    unsigned long psize : 8;            /* sceSifCmdHdr, with its sizes in a doubleword */
    unsigned long dsize : 24;
    unsigned int daddr;
    unsigned int fcode, opt;
    int size, flag;
    char arg[80];
};

int gFileRpcReady __attribute__((section(".data"))) = 0;
static union FileRpcRequest gFileRpcRequest __attribute__((aligned(64)));
static int gFileRpcResult[16] __attribute__((aligned(64)));
static char gFileReadEdges[64] __attribute__((aligned(64)));
static struct FileSlot gFileSlots[FILE_SLOT_COUNT] __attribute__((aligned(64)));
static sceSifClientData gFileRpcClient __attribute__((aligned(64)));

int gIopHeapRpcState = -1;
static sceSifClientData gIopHeapRpcClient __attribute__((aligned(64)));
static int gIopHeapRpcResult __attribute__((aligned(64)));
static int gIopHeapAllocRequest __attribute__((aligned(64)));
static unsigned int gIopHeapFreeRequest __attribute__((aligned(64)));
static struct IopHeapLoadRequest gIopHeapLoadRequest __attribute__((aligned(64)));

int gLoadFileRpcState = -1;
static union LoadFilePacket gLoadFileRpcPacket __attribute__((aligned(64)));
static sceSifClientData gLoadFileRpcClient __attribute__((aligned(64)));

static struct IopResetPacket gIopResetPacket __attribute__((aligned(64)));

struct FileSlot *new_iob(void)
{
    struct FileSlot *slot;

    DI();
    for (slot = gFileSlots; slot < gFileSlots + FILE_SLOT_COUNT; ++slot) {
        if (!slot->flags) {
            slot->flags = FILE_SLOT_IN_USE;
            EI();
            return slot;
        }
    }
    EI();
    return 0;
}

struct FileSlot *get_iob(unsigned int fd)
{
    if (fd >= FILE_SLOT_COUNT)
        return 0;
    return &gFileSlots[fd];
}

int sceFsInit(void)
{
    struct FileSlot *slot;
    int delay;

    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&gFileRpcClient, FILE_SERVICE, 0) < 0)
            return -1;
        if (gFileRpcClient.serve)
            break;
        for (delay = SIF_RPC_RETRY_DELAY; delay--; )
            ;
    }

    for (slot = gFileSlots; slot < gFileSlots + FILE_SLOT_COUNT; ++slot)
        slot->flags = 0;
    sceSifWriteBackDCache(gFileReadEdges, sizeof(gFileReadEdges));
    gFileRpcReady = 1;
    return 0;
}

int sceFsReset(void)
{
    gFileRpcReady = 0;
    return 0;
}

int sceOpen(char *path, int flags)
{
    union FileRpcRequest *request = &gFileRpcRequest;
    struct FileSlot *slot;
    int i, result;

    if (!gFileRpcReady)
        sceFsInit();
    slot = new_iob();
    if (!slot)
        return -19;     /* all are open */

    for (i = 0; i < 1024 && (request->open.path[i] = path[i]); ++i)
        ;
    if (i == 1024) {
        request->open.path[1023] = 0;
        i = 1023;
    }
    request->open.flags = flags & 0x0fffffff;
    if (sceSifCallRpc(&gFileRpcClient, FILE_OPEN, 0,
                      &gFileRpcRequest, sizeof(request->open.flags) + i + 1,
                      gFileRpcResult, sizeof(int), 0, 0) < 0)
        return -1;

    /* Read uncached, because the IOP wrote it. */
    result = *(int *)UNCACHED_ALIAS(gFileRpcResult);
    if (result < 0) {
        slot->flags = 0;
        return result;
    }
    slot->fd = result;
    slot->flags |= flags;
    return slot - gFileSlots;
}

int sceClose(int fd)
{
    union FileRpcRequest *request = &gFileRpcRequest;
    struct FileSlot *slot = get_iob(fd);

    if (!gFileRpcReady)
        return -1;
    if (!slot || !slot->flags)
        return -9;      /* not an open file */

    request->fd = slot->fd;
    if (sceSifCallRpc(&gFileRpcClient, FILE_CLOSE, 0,
                      request, sizeof(request->fd), gFileRpcResult, sizeof(int), 0, 0) < 0)
        return -1;
    slot->flags = 0;
    return gFileRpcResult[0];
}

int sceLseek(int fd, int offset, int whence)
{
    union FileRpcRequest *request = &gFileRpcRequest;
    int mode;
    struct FileSlot *slot = get_iob(fd);

    if (!gFileRpcReady)
        return -1;
    if (!slot || !slot->flags)
        return -9;      /* not an open file */

    request->seek.fd = slot->fd;
    request->seek.offset = offset;
    request->seek.whence = whence;
    if (slot->flags & SCE_NOWAIT)
        mode = SIF_RPCM_NOWAIT;
    else
        mode = 0;
    if (sceSifCallRpc(&gFileRpcClient, FILE_LSEEK, mode,
                      request, sizeof(request->seek), gFileRpcResult, sizeof(int), 0, 0) < 0)
        return -1;
    if (slot->flags & SCE_NOWAIT)
        return 0;
    return gFileRpcResult[0];
}

void fs_read_intr(void *data)
{
    struct FileReadEdges *edges = (struct FileReadEdges *)UNCACHED_ALIAS(data);
    unsigned char *dst;
    int i;

    if (edges->startSize > 0) {
        dst = (unsigned char *)UNCACHED_ALIAS(edges->start);
        for (i = 0; i < edges->startSize; i++)
            dst[i] = edges->startData[i];
    }
    if (edges->endSize > 0) {
        dst = (unsigned char *)UNCACHED_ALIAS(edges->end);
        for (i = 0; i < edges->endSize; i++)
            dst[i] = edges->endData[i];
    }
}

int sceRead(int fd, void *buf, int nbyte)
{
    union FileRpcRequest *request = &gFileRpcRequest;
    int mode;
    struct FileSlot *slot = get_iob(fd);

    if (!gFileRpcReady)
        return -1;
    if (!slot || !slot->flags)
        return -9;      /* not an open file */

    request->read.fd = slot->fd;
    request->read.buf = (unsigned int)buf;
    request->read.nbyte = nbyte;
    request->read.edges = (unsigned int)gFileReadEdges;
    if (slot->flags & SCE_NOWAIT)
        mode = SIF_RPCM_NOWAIT;
    else
        mode = 0;
    if (!(slot->flags & SCE_NOWBDC))
        sceSifWriteBackDCache(buf, nbyte);
    if (sceSifCallRpc(&gFileRpcClient, FILE_READ, mode,
                      request, sizeof(request->read), gFileRpcResult, sizeof(int),
                      fs_read_intr, gFileReadEdges) < 0)
        return -1;
    if (slot->flags & SCE_NOWAIT)
        return 0;
    return gFileRpcResult[0];
}

int sceWrite(int fd, void *buf, int nbyte)
{
    union FileRpcRequest *request = &gFileRpcRequest;
    int mode = 0;
    struct FileSlot *slot = get_iob(fd);
    int prefix, i;

    if (!gFileRpcReady)
        return -1;
    if (!slot || !slot->flags)
        return -9;      /* not an open file */
    request->write.fd = slot->fd;
    request->write.nbyte = nbyte;
    request->write.buf = (unsigned int)buf;
    if (!((unsigned int)buf & 15))
        prefix = 0;
    else
        prefix = (((unsigned int)buf >> 4) << 4) + 16 - (unsigned int)buf;
    if (nbyte < prefix)
        prefix = nbyte;
    if (slot->flags & SCE_NOWAIT)
        mode |= SIF_RPCM_NOWAIT;
    if (!(slot->flags & SCE_NOWBDC))
        sceSifWriteBackDCache(buf, nbyte);
    buf = UNCACHED_ALIAS(buf);
    request->write.prefix = prefix;
    for (i = 0; i < prefix; ++i)
        request->write.data[i] = ((char *)buf)[i];
    if (sceSifCallRpc(&gFileRpcClient, FILE_WRITE, mode,
                      &gFileRpcRequest, sizeof(request->write), gFileRpcResult, sizeof(int),
                      0, 0) < 0)
        return -1;
    if (slot->flags & SCE_NOWAIT)
        return 0;
    return gFileRpcResult[0];
}

int sceIoctl(int fd, int request, void *arg)
{
    /* The frame reserves a local packet but sends no ioctl RPC.
       Its field layout is inferred from the arguments. */
    struct IoctlRequest {
        int fd, command;
        unsigned int arg;
    } packet;
    struct FileSlot *slot = get_iob(fd);

    if (!gFileRpcReady)
        return -1;
    if (!slot || !slot->flags)
        return -9;      /* not an open file */

    if (request == SCE_FS_EXECUTING) {
        if (!sceSifCheckStatRpc(&gFileRpcClient.rpcd))
            *(int *)arg = 0;
        else
            *(int *)arg = 1;
        return 0;
    }
    if (slot->flags & SCE_NOWAIT)
        return 0;
    return gFileRpcResult[0];
}

int sceSifInitIopHeap(void)
{
    int delay;

    for (;;) {
        if (sceSifBindRpc(&gIopHeapRpcClient, IOP_HEAP_SERVICE, 0) < 0)
            return -1;
        if (gIopHeapRpcClient.serve) {
            gIopHeapRpcState = 0;
            break;
        }
        for (delay = SIF_RPC_RETRY_DELAY; delay--; )
            ;
    }
    return 0;
}

void *sceSifAllocIopHeap(int size)
{
    if (gIopHeapRpcState < 0)
        return 0;
    gIopHeapAllocRequest = size;
    if (sceSifCallRpc(&gIopHeapRpcClient, IOP_HEAP_ALLOC, 0,
                      &gIopHeapAllocRequest, sizeof(gIopHeapAllocRequest),
                      &gIopHeapRpcResult, sizeof(gIopHeapRpcResult), 0, 0) < 0)
        return 0;
    return (void *)gIopHeapRpcResult;
}

int sceSifFreeIopHeap(void *addr)
{
    if (gIopHeapRpcState < 0)
        return 0;
    gIopHeapFreeRequest = (unsigned int)addr;
    if (sceSifCallRpc(&gIopHeapRpcClient, IOP_HEAP_FREE, 0,
                      &gIopHeapFreeRequest, sizeof(gIopHeapFreeRequest),
                      &gIopHeapRpcResult, sizeof(gIopHeapRpcResult), 0, 0) < 0)
        return -1;
    return gIopHeapRpcResult;
}

int sceSifLoadIopHeap(char *path, void *addr)
{
    int i;

    if (gIopHeapRpcState < 0)
        return 0;
    for (i = 0; i < 252 && (gIopHeapLoadRequest.path[i] = path[i]); ++i)
        ;
    if (i == 252) {
        gIopHeapLoadRequest.path[251] = 0;
        i = 251;
    }
    gIopHeapLoadRequest.addr = (unsigned int)addr;
    gIopHeapLoadRequest.path[251] = 0;
    if (sceSifCallRpc(&gIopHeapRpcClient, IOP_HEAP_LOAD, 0,
                      &gIopHeapLoadRequest, sizeof(gIopHeapLoadRequest.addr) + i + 1,
                      &gIopHeapRpcResult, sizeof(gIopHeapRpcResult), 0, 0) < 0)
        return -1;
    return gIopHeapRpcResult;
}

int _lf_bind(void)
{
    int delay;

    if (gLoadFileRpcState < 0) {
        do {
            if (sceSifBindRpc(&gLoadFileRpcClient, LOAD_FILE_SERVICE, 0) < 0)
                return -1;
            if (gLoadFileRpcClient.serve) {
                gLoadFileRpcState = 0;
                break;
            }
            for (delay = SIF_RPC_RETRY_DELAY; delay--; )
                ;
        } while (1);
    }
    return 0;
}

int sceSifLoadFileReset(void)
{
    gLoadFileRpcState = -1;
    return 0;
}

int _sceSifLoadModule(const char *path, int arglen, const char *args, unsigned int command)
{
    if (_lf_bind() < 0)
        return LOAD_FILE_BIND_FAILED;
    strncpy(gLoadFileRpcPacket.file.path, path, sizeof(gLoadFileRpcPacket.file.path));
    gLoadFileRpcPacket.file.path[251] = 0;
    if (args) {
        strncpy(gLoadFileRpcPacket.file.args, args, sizeof(gLoadFileRpcPacket.file.args));
        gLoadFileRpcPacket.file.args[251] = 0;
    } else {
        gLoadFileRpcPacket.file.args[0] = 0;
    }
    gLoadFileRpcPacket.file.arglen = arglen;
    if (sceSifCallRpc(&gLoadFileRpcClient, command, 0,
                      &gLoadFileRpcPacket, sizeof(gLoadFileRpcPacket.file),
                      &gLoadFileRpcPacket, sizeof(int), 0, 0) < 0)
        return LOAD_FILE_CALL_FAILED;
    return gLoadFileRpcPacket.moduleResult;
}

int sceSifLoadModule(char *path, int arglen, char *args)
{
    return _sceSifLoadModule(path, arglen, args, LOAD_FILE_MODULE);
}

int _sceSifLoadElfPart(const char *path, const char *section, sceExecData *exec, int command)
{
    if (_lf_bind() < 0)
        return LOAD_FILE_BIND_FAILED;
    strncpy(gLoadFileRpcPacket.file.path, path, sizeof(gLoadFileRpcPacket.file.path));
    gLoadFileRpcPacket.file.path[251] = 0;
    strncpy(gLoadFileRpcPacket.file.args, section, sizeof(gLoadFileRpcPacket.file.args));
    gLoadFileRpcPacket.file.args[251] = 0;
    if (sceSifCallRpc(&gLoadFileRpcClient, command, 0,
                      &gLoadFileRpcPacket, sizeof(gLoadFileRpcPacket.file),
                      &gLoadFileRpcPacket, sizeof(sceExecData), 0, 0) < 0)
        return LOAD_FILE_CALL_FAILED;
    if (!gLoadFileRpcPacket.exec.epc)
        return LOAD_FILE_NOT_LOADED;
    exec->epc = gLoadFileRpcPacket.exec.epc;
    exec->gp = gLoadFileRpcPacket.exec.gp;
    return 0;
}

int sceSifLoadElfPart(char *path, char *section, sceExecData *exec)
{
    return _sceSifLoadElfPart(path, section, exec, LOAD_FILE_ELF);
}

int sceSifLoadElf(char *path, sceExecData *exec)
{
    return _sceSifLoadElfPart(path, "all", exec, LOAD_FILE_ELF);
}

int sceSifGetIopAddr(unsigned int address, void *value, unsigned int width)
{
    if (_lf_bind() < 0)
        return LOAD_FILE_BIND_FAILED;
    if (width > SCE_SIF_TYPEINT)
        return LOAD_FILE_BAD_TYPE;
    gLoadFileRpcPacket.memory.address = address;
    gLoadFileRpcPacket.memory.width = width;
    if (sceSifCallRpc(&gLoadFileRpcClient, LOAD_FILE_GET_ADDR, 0,
                      &gLoadFileRpcPacket, sizeof(gLoadFileRpcPacket.memory),
                      &gLoadFileRpcPacket, sizeof(gLoadFileRpcPacket.memory), 0, 0) < 0)
        return LOAD_FILE_CALL_FAILED;
    if (width == SCE_SIF_TYPECHAR)
        *(unsigned char *)value = gLoadFileRpcPacket.value.byte;
    else if (width == SCE_SIF_TYPESHORT)
        *(unsigned short *)value = gLoadFileRpcPacket.value.half;
    else if (width == SCE_SIF_TYPEINT)
        *(unsigned int *)value = gLoadFileRpcPacket.value.word;
    else
        return LOAD_FILE_BAD_TYPE;
    return 0;
}

int sceSifSetIopAddr(unsigned int address, const void *value, int width)
{
    if (_lf_bind() < 0)
        return LOAD_FILE_BIND_FAILED;
    gLoadFileRpcPacket.memory.address = address;
    gLoadFileRpcPacket.memory.width = width;
    if (width == SCE_SIF_TYPECHAR)
        gLoadFileRpcPacket.memory.data.byte = *(const unsigned char *)value;
    else if (width == SCE_SIF_TYPESHORT)
        gLoadFileRpcPacket.memory.data.half = *(const unsigned short *)value;
    else if (width == SCE_SIF_TYPEINT)
        gLoadFileRpcPacket.memory.data.word = *(const unsigned int *)value;
    else
        return LOAD_FILE_BAD_TYPE;
    if (sceSifCallRpc(&gLoadFileRpcClient, LOAD_FILE_SET_ADDR, 0,
                      &gLoadFileRpcPacket, sizeof(gLoadFileRpcPacket.memory),
                      &gLoadFileRpcPacket, 16, 0, 0) < 0)
        return LOAD_FILE_CALL_FAILED;
    return 0;
}

int sceSifResetIop(const char *arg, int flag)
{
    sceSifDmaData dma;
    unsigned int address;
    int i;

    sceSifStopDma();
    address = sceSifGetReg(SIF_KERNEL_IOP_BUFFER);
    gIopResetPacket.flag = flag;
    for (i = 0; arg[i]; ++i)
        gIopResetPacket.arg[i] = arg[i];
    gIopResetPacket.size = i;
    gIopResetPacket.daddr = 0;
    gIopResetPacket.fcode = SIF_CMDC_RESET_CMD;
    gIopResetPacket.dsize = 0;
    gIopResetPacket.psize = sizeof(gIopResetPacket);
    dma.data = (unsigned int)&gIopResetPacket;
    dma.addr = address;
    dma.size = sizeof(gIopResetPacket);
    dma.mode = SIF_DMA_ERT | SIF_DMA_INT_O;
    sceSifWriteBackDCache(&gIopResetPacket, sizeof(gIopResetPacket));
    if (sceSifSetDma(&dma, 1)) {
        sceSifSetReg(SIF_SMFLG, IOP_FLAG_ALIVE);
        sceSifSetReg(SIF_SMFLG, SIF_CMD_FLG);
        sceSifSetReg(SIF_KERNEL_RPC_READY, 0);
        sceSifSetReg(SIF_KERNEL_IOP_BUFFER, 0);
        return 1;
    }
    return 0;
}

int sceSifIsAliveIop(void)
{
    if (sceSifGetReg(SIF_SMFLG) & IOP_FLAG_ALIVE)
        return 1;
    return 0;
}

int sceSifSyncIop(void)
{
    if (sceSifGetReg(SIF_SMFLG) & IOP_FLAG_BOOT_DONE) {
        sceSifSetReg(SIF_SMFLG, IOP_FLAG_BOOT_DONE);
        sceTtyInit();
        return 1;
    }
    return 0;
}

int sceSifRebootIop(char *arg)
{
    char command[80];
    const char *prefix = "rom0:UDNL ";
    char *out = arg;

    while (*out)
        ++out;
    if (sizeof("rom0:UDNL ") + (unsigned int)out - (unsigned int)arg > sizeof(command)) {
        printf("too long parameter '%s'\n", arg);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    out = command;
    while (*prefix)
        *out++ = *prefix++;
    while (*arg)
        *out++ = *arg++;
    *out = 0;
    return sceSifResetIop(command, 0);
}

int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)(int, int, void *))
{
    unsigned int args[3];

    args[0] = protocol;
    args[1] = (unsigned int)opt;
    args[2] = (unsigned int)handler;
    return Deci2Call(1, args);
}

int sceDeci2Close(int socket)
{
    unsigned int args[1];

    args[0] = socket;
    return Deci2Call(2, args);
}

int sceDeci2ReqSend(int socket, char dest)
{
    unsigned int args[2];

    args[0] = socket;
    args[1] = dest;
    return Deci2Call(3, args);
}

void sceDeci2Poll(int socket)
{
    unsigned int args[1];

    args[0] = socket;
    Deci2Call(4, args);
}

int sceDeci2ExRecv(int socket, void *buf, unsigned short len)
{
    unsigned int args[3];

    args[0] = socket;
    args[1] = (unsigned int)buf;
    args[2] = len;
    return Deci2Call(-5, args);
}

int sceDeci2ExSend(int socket, void *buf, unsigned short len)
{
    unsigned int args[3];

    args[0] = socket;
    args[1] = (unsigned int)buf;
    args[2] = len;
    return Deci2Call(-6, args);
}

int sceDeci2ExReqSend(int socket, char dest)
{
    unsigned int args[2];

    args[0] = socket;
    args[1] = dest;
    return Deci2Call(-7, args);
}

int sceDeci2ExLock(int socket)
{
    unsigned int args[1];

    args[0] = socket;
    return Deci2Call(-8, args);
}

int sceDeci2ExUnLock(int socket)
{
    unsigned int args[1];

    args[0] = socket;
    return Deci2Call(-9, args);
}

void kputs(const char *text)
{
    unsigned int args[1];

    args[0] = (unsigned int)text;
    Deci2Call(16, args);
}
