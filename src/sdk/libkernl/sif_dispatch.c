#include <eekernel.h>
#include <eeregs.h>
#include "sif_internal.h"

enum { SIF_DMAC_CHANNEL = 5 };          /* SIF0, from the IOP to the EE */

static unsigned char gSifCmdReceiveBuffer[128] __attribute__((aligned(64)));
static unsigned char gSifCmdSecondaryBuffer[64] __attribute__((aligned(64)));
static sceSifCmdCSData gSifCmdAddressPacket;
static int gSifCmdDmaHandlerId;
static struct SifCmdState gSifCmdState;
static sceSifCmdData gSifCmdSystemHandlers[32] __attribute__((aligned(64)));
static unsigned int gSifSregs[32] __attribute__((aligned(64)));

void _set_sreg(void *data, void *arg)
{
    sceSifCmdSRData *cmd = data;
    struct SifCmdState *state = arg;
    state->sregs[cmd->rno] = cmd->value;
}

void _change_addr(void *data, void *arg)
{
    sceSifCmdCSData *cmd = data;
    struct SifCmdState *state = arg;
    state->iopBuffer = (sceSifCmdHdr *)cmd->newaddr;
}

unsigned int sceSifGetSreg(int index)
{
    return gSifSregs[index];
}

unsigned int sceSifSetSreg(int index, unsigned int value)
{
    return gSifSregs[index] = value;
}

struct SifCmdState *sceSifGetDataTable(void)
{
    return &gSifCmdState;
}

void sceSifInitCmd(void)
{
    sceSifCmdData *cmd;
    int i;

    DI();
    /* The IOP writes the packets, so the EE reads them uncached. */
    gSifCmdState.receive = (sceSifCmdHdr *)UNCACHED_ALIAS(gSifCmdReceiveBuffer);
    gSifCmdState.secondaryBuffer = (sceSifCmdHdr *)UNCACHED_ALIAS(gSifCmdSecondaryBuffer);
    gSifCmdState.iopBuffer = 0;
    gSifCmdState.system = gSifCmdSystemHandlers;
    gSifCmdState.systemCount = 32;
    gSifCmdState.user = 0;
    gSifCmdState.userCount = 0;
    gSifCmdState.sregs = gSifSregs;

    cmd = gSifCmdState.system;
    for (i = 31; i >= 0; --i, ++cmd) {
        cmd->func = 0;
        cmd->data = 0;
    }
    for (i = 31; i >= 0; --i)
        gSifSregs[i] = 0;
    gSifCmdSystemHandlers[0].func = _change_addr;
    gSifCmdSystemHandlers[0].data = &gSifCmdState;
    gSifCmdSystemHandlers[1].func = _set_sreg;
    gSifCmdSystemHandlers[1].data = &gSifCmdState;

    i = D_STAT_CIS5_M;
    EI();
    FlushCache(0);
    if (*D_STAT & i)
        *D_STAT = i;
    if (!(*D5_CHCR & D_CHCR_STR_M))
        sceSifSetDChain();
    gSifCmdDmaHandlerId = AddDmacHandler(SIF_DMAC_CHANNEL, dispatchSifCommand, 0);
    EnableDmac(SIF_DMAC_CHANNEL);

    /* The kernel still has the address if a program before this one started the library. */
    gSifCmdState.iopBuffer = (sceSifCmdHdr *)sceSifGetReg(SIF_KERNEL_IOP_BUFFER);
    if (gSifCmdState.iopBuffer) {
        gSifCmdAddressPacket.newaddr = gSifCmdReceiveBuffer;
        sceSifSendCmd(SIF_CMDC_CHANGE_SADDR, &gSifCmdAddressPacket, sizeof(gSifCmdAddressPacket),
                      0, 0, 0);
        return;
    }

    /* On first use the IOP publishes its command buffer in SMCOM. */
    while (!(sceSifGetReg(SIF_SMFLG) & SIF_CMD_FLG))
        ;
    gSifCmdState.iopBuffer = (sceSifCmdHdr *)sceSifGetReg(SIF_SMCOM);
    sceSifSetReg(SIF_KERNEL_IOP_BUFFER, (unsigned int)gSifCmdState.iopBuffer);
    sceSifSetReg(SIF_KERNEL_CMD_STATE, (unsigned int)&gSifCmdState);
    gSifCmdAddressPacket.newaddr = gSifCmdReceiveBuffer;
    gSifCmdAddressPacket.chdr.opt = 0;
    sceSifSendCmd(SIF_CMDC_INIT_CMD, &gSifCmdAddressPacket, sizeof(gSifCmdAddressPacket),
                  0, 0, 0);
}

void sceSifExitCmd(void)
{
    DisableDmac(SIF_DMAC_CHANNEL);
    RemoveDmacHandler(SIF_DMAC_CHANNEL, gSifCmdDmaHandlerId);
}

sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *table, int count)
{
    sceSifCmdData *old = gSifCmdState.user;
    gSifCmdState.user = table;
    gSifCmdState.userCount = count;
    return old;
}

sceSifCmdData *sceSifSetSysCmdBuffer(sceSifCmdData *table, int count)
{
    sceSifCmdData *old = gSifCmdState.system;
    gSifCmdState.system = table;
    gSifCmdState.systemCount = count;
    return old;
}

void sceSifAddCmdHandler(unsigned int command, sceSifCmdHandler handler, void *data)
{
    if (command & SIF_CMDI_SYSTEM) {
        gSifCmdState.system[command & ~SIF_CMDI_SYSTEM].func = handler;
        gSifCmdState.system[command & ~SIF_CMDI_SYSTEM].data = data;
    } else {
        gSifCmdState.user[command].func = handler;
        gSifCmdState.user[command].data = data;
    }
}

void sceSifRemoveCmdHandler(unsigned int command)
{
    if (command & SIF_CMDI_SYSTEM) {
        gSifCmdState.system[command & ~SIF_CMDI_SYSTEM].func = 0;
    } else {
        gSifCmdState.user[command].func = 0;
    }
}

unsigned int sendSifCommand(unsigned int command, int mode, sceSifCmdHdr *packet, int packetSize,
                            unsigned char *src, unsigned char *dest, int size)
{
    sceSifDmaData dma[2];
    sceSifCmdHdr *header;
    int count;

    if (packetSize < 16 || packetSize > 112)
        return 0;

    header = packet;
    count = 0;
    /* The data goes first, so that it is there when the command raises the interrupt. */
    if (size > 0) {
        dma[count].data = (unsigned int)src;
        dma[count].addr = (unsigned int)dest;
        dma[count].size = size;
        dma[count].mode = 0;
        ++count;
        header->dsize = size;
        header->daddr = (unsigned int)dest;
        if (mode & SIF_CMDM_WBDC)
            sceSifWriteBackDCache(src, size);
    } else {
        header->dsize = 0;
        header->daddr = 0;
    }

    header->psize = packetSize;
    header->fcode = command;
    dma[count].data = (unsigned int)packet;
    dma[count].addr = (unsigned int)gSifCmdState.iopBuffer;
    dma[count].size = packetSize;
    dma[count].mode = SIF_DMA_ERT | SIF_DMA_INT_O;
    ++count;
    sceSifWriteBackDCache(packet, packetSize);
    if (mode & SIF_CMDM_INTR)
        return isceSifSetDma(dma, count);
    return sceSifSetDma(dma, count);
}

unsigned int sceSifSendCmd(unsigned int command, void *packet, int packetSize,
                           void *src, void *dest, int size)
{
    return sendSifCommand(command, 0, (sceSifCmdHdr *)packet, packetSize,
                          (unsigned char *)src, (unsigned char *)dest, size);
}

unsigned int isceSifSendCmd(unsigned int command, void *packet, int packetSize,
                            void *src, void *dest, int size)
{
    return sendSifCommand(command, SIF_CMDM_INTR, (sceSifCmdHdr *)packet, packetSize,
                          (unsigned char *)src, (unsigned char *)dest, size);
}

/* The SDK declares isceSifSetDChain without a result. Here it was called as a function that
   returns one, which decides the registers of the dispatcher. */
extern int rearmSifDmaChain(void) __asm__("isceSifSetDChain");

int dispatchSifCommand(int channel)
{
    u_long128 packet[7];
    u_long128 *src;
    struct SifCmdState *state = &gSifCmdState;
    volatile sceSifCmdHdr *header;
    sceSifCmdHandler handler;
    int n, i;

    EI();
    header = state->receive;
    n = header->psize;
    if (!n)
        return 0;
    n = (n + 15) / 16;
    /* The packet is copied before the channel starts again. */
    header->psize = 0;
    src = (u_long128 *)header;
    for (i = 0; i < n; ++i)
        packet[i] = *src++;

    rearmSifDmaChain();
    header = (sceSifCmdHdr *)packet;
    if (header->fcode & SIF_CMDI_SYSTEM) {
        n = header->fcode & ~SIF_CMDI_SYSTEM;
        if (n < state->systemCount) {
            handler = state->system[n].func;
            if (handler)
                handler(packet, state->system[n].data);
        }
    } else {
        n = header->fcode;
        if (n < state->userCount) {
            handler = state->user[n].func;
            if (handler)
                handler(packet, state->user[n].data);
        }
    }
    return 0;
}
