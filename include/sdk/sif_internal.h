#ifndef SIF_INTERNAL_H
#define SIF_INTERNAL_H

/* Records, variables and routines of the SIF commands and RPC that libkernl keeps to itself. */

#include <eekernel.h>
#include <sif.h>
#include <sifcmd.h>
#include <sifrpc.h>

/* The linker places _gp in .bss, not small data. Declaring a 16-byte array
   alias lets -G8 units emit lui/addiu instead of GP-rel without conflicting
   with <eekernel.h>'s plain `extern void *_gp`. */
extern unsigned char g_sifLinkerGp[16] __asm__("_gp");

/* Turns of an empty loop between two attempts to reach an IOP RPC server. */
#define SIF_RPC_RETRY_DELAY     0x100000

/* The same memory, past the data cache: what the IOP writes and reads. */
#define UNCACHED_ALIAS(address) ((char *)((unsigned int)(address) | 0x20000000))

/* Commands between the two sides of an RPC. */
#define RPC_COMMAND_END         (SIF_CMDI_SYSTEM | 8)
#define RPC_COMMAND_BIND        (SIF_CMDI_SYSTEM | 9)
#define RPC_COMMAND_CALL        (SIF_CMDI_SYSTEM | 10)
#define RPC_COMMAND_OTHER_DATA  (SIF_CMDI_SYSTEM | 12)

/* Registers that the EE kernel keeps for sceSifGetReg and sceSifSetReg beside the real ones. */
#define SIF_KERNEL_IOP_BUFFER   (SIF_CMDI_SYSTEM | 0)
#define SIF_KERNEL_CMD_STATE    (SIF_CMDI_SYSTEM | 1)
#define SIF_KERNEL_RPC_READY    (SIF_CMDI_SYSTEM | 2)

/* Bits of the flags that the IOP shows in SIF_SMFLG, beside SIF_CMD_FLG. */
#define IOP_FLAG_ALIVE          0x10000
#define IOP_FLAG_BOOT_DONE      0x40000

struct SifCmdState {
    volatile sceSifCmdHdr *receive;     /* gSifCmdReceiveBuffer, uncached */
    volatile sceSifCmdHdr *secondaryBuffer; /* gSifCmdSecondaryBuffer, uncached */
    volatile sceSifCmdHdr *iopBuffer;   /* where the IOP reads its commands */
    sceSifCmdData *system;              /* handlers of the commands with SIF_CMDI_SYSTEM */
    int systemCount;
    sceSifCmdData *user;
    int userCount;
    unsigned int *sregs;
};

/* The packets of an RPC have 64 bytes and begin alike. */
enum {
    RPC_PACKET_USED = 1,
    RPC_PACKET_INDEXED = 4              /* the number of the packet is in the upper half */
};

struct SifRpcPacket {
    sceSifCmdHdr header;
    unsigned int flags;
    struct SifRpcPacket *self;
    unsigned int id;
    void *client;                       /* sceSifClientData or sceSifReceiveData */
    union {
        unsigned int service;           /* to bind to */
        struct {
            unsigned int command;
            int sendSize;
            unsigned int *recv;
            int recvSize;
            int reply;                  /* 0: nobody waits for the end of the call */
            void *server;
        } call;
        struct {
            unsigned char *src, *dest;
            int size;
        } otherData;
        unsigned int words[8];
    } body;
};

/* Goes back to the client. */
struct SifRpcReply {
    sceSifCmdHdr header;
    unsigned int flags;
    struct SifRpcPacket *request;
    unsigned int id;
    sceSifRpcData *client;
    unsigned int command;               /* that it answers */
    union {
        struct {
            sceSifServeData *server;
            unsigned char *buffer, *callbackBuffer;
        } bind;
        unsigned int words[7];
    } body;
};

struct SifRpcState {
    unsigned int nextId;
    struct SifRpcPacket *packets;
    int packetCount;
    int unused12, unused16;             /* cleared, never read */
    struct SifRpcReply *replies;
    int replyCount;
    struct SifRpcReply *indexedReplies;     /* one for each packet of the other side */
    int indexedCount;
    int replyIndex;
    sceSifQueueData *queues;
};

extern char _end[];
extern int gSifRpcReady;
extern void (*gConsolePutChar)(int);

void print(const char *text);
void serialPutchar(int ch);
void kputs(const char *text);
int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)(int, int, void *));
int sceDeci2ReqSend(int socket, char dest);
void sceDeci2Poll(int socket);
int sceDeci2ExRecv(int socket, void *buf, unsigned short len);
int sceDeci2ExSend(int socket, void *buf, unsigned short len);

int dispatchSifCommand(int channel);
int sceSifExitRpc(void);
void sceSifStopDma(void);
void _set_sreg(void *data, void *arg);
void _change_addr(void *data, void *arg);
unsigned int sceSifGetReg(unsigned int);
int sceSifSetReg(unsigned int, unsigned int);

struct SifRpcPacket *_sceRpcGetPacket(struct SifRpcState *state);
struct SifRpcReply *_sceRpcGetFPacket(struct SifRpcState *state);
struct SifRpcReply *_sceRpcGetFPacket2(struct SifRpcState *state, int index);

#endif
