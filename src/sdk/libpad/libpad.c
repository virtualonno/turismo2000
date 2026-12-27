/* PS2 libpad RPC client: initializes padman, tracks two ports with eight slots, and exposes pad reports, requests, modes, and actuator commands. */
#include "ee_kernel_calls.h"
#include <sifcmd.h>
#include <libpad.h>
#include "c_library.h"
#include "pad_internal.h"

int gPadInitialized = 0;
static sceSifClientData gPadRpcClients[2] __attribute__((aligned(16)));
static struct PadSlot gPadSlots[2][8];
static PadRpcBuffer gPadRpcBuffer __attribute__((aligned(16)));

/* Initializes libpad, binds both pad RPC clients, and initializes the pad ports. */
int scePadInit(int mode)
{
    int delay;

    if (sizeof(struct PadReport) != 128)
        printf("tPadDma Structure Invalid\n");
    if (gPadInitialized) {
        printf("WARRNING : Already Initialize\n");
        return 1;
    }
    gPadInitialized = 1;
    sceSifInitRpc(0);
    for (;;) {
        sceSifBindRpc(&gPadRpcClients[0], PAD_SERVICE_COMMAND, 0);
        if (gPadRpcClients[0].serve)
            break;
        delay = 0x10000;
        while (delay--)
            ;
    }
    for (;;) {
        sceSifBindRpc(&gPadRpcClients[1], PAD_SERVICE_UNUSED, 0);
        if (gPadRpcClients[1].serve)
            break;
        delay = 0x10000;
        while (delay--)
            ;
    }
    return scePadInit2(mode);
}

/* Clears the two-port slot table and sends the pad initialization request. */
int scePadInit2(int mode)
{
    int i;

    for (i = 0; i < 8; ++i) {
        gPadSlots[0][i].open = 0;
        gPadSlots[0][i].unused4[1] = 0;
        gPadSlots[0][i].unused4[0] = 0;
        gPadSlots[1][i].open = 0;
        gPadSlots[1][i].unused4[1] = 0;
        gPadSlots[1][i].unused4[0] = 0;
    }
    gPadRpcBuffer.command = PAD_RPC_INIT;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadPortInit: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word3;
}

/* Sends the pad shutdown request and clears initialization state on success. */
int scePadEnd(void)
{
    int result;

    gPadRpcBuffer.command = PAD_RPC_END;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadClose: rpc error\n");
        return 0;
    }
    result = gPadRpcBuffer.word3;
    if (result == 1)
        gPadInitialized = 0;
    return result;
}

/* Initializes a double report buffer and opens one pad port and slot. */
int scePadPortOpen(int port, int slot, u_long128 *addr)
{
    struct PadReport *report;
    int i;

    if ((unsigned int)addr & 15) {
        printf("PadPortOpen: addr is not 16 byte align.\n");
        return 0;
    }
    report = (struct PadReport *)addr;
    for (i = 0; i < 2; ++i, ++report) {
        report->frame = 0;
        report->state = scePadStateFindCTP1;
        report->unused6 = 0;
        memset(report->data, 0xff, sizeof(report->data));
        report->length = 0;
    }
    gPadRpcBuffer.command = PAD_RPC_PORT_OPEN;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    gPadRpcBuffer.word4 = (int)addr;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadPortOpen: rpc error\n");
        return 0;
    }
    gPadSlots[port][slot].open = 1;
    gPadSlots[port][slot].reports = (struct PadReportPair *)addr;
    return gPadRpcBuffer.word3;
}

/* Closes one pad port and slot through the pad RPC service. */
int scePadPortClose(int port, int slot)
{
    gPadRpcBuffer.command = PAD_RPC_PORT_CLOSE;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadPortClose: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word3;
}

/* Copies the newest DMA pad report into the caller's data buffer. */
int scePadRead(int port, int slot, unsigned char *data)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    memcpy(data, reports->report[index].data, reports->report[index].length);
    return reports->report[index].length;
}

/* Returns the newest pad state, exposing a busy request as command execution. */
int scePadGetState(int port, int slot)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    if (reports->report[index].state == scePadStateStable
        && scePadGetReqState(port, slot) == scePadReqStateBusy)
        return scePadStateExecCmd;
    return reports->report[index].state;
}

char gPadVersion[16] = "PsIIlibpad  143";
const char *gPadStateNames[8] = {
    "DISCONNECT",
    "",
    "FINDCTP1",
    "",
    "",
    "EXECCMD",
    "STABLE",
    "ERROR"
};

/* Converts a pad state code to its diagnostic string. */
void scePadStateIntToStr(int state, char *str)
{
    if ((unsigned int)state < 8)
        strcpy(str, gPadStateNames[state]);
    else
        strcpy(str, "");
}

/* Writes the pending request state into the newest pad report. */
int scePadSetReqState(int port, int slot, int state)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    reports->report[index].request = state;
    return 1;
}

/* Returns the pending request state from the newest pad report. */
int scePadGetReqState(int port, int slot)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    return reports->report[index].request;
}

const char *gPadRequestStateNames[3] = {
    "COMPLETE",
    "FAILED",
    "BUSY"
};

/* Converts a pad request state code to its diagnostic string. */
void scePadReqIntToStr(int state, char *str)
{
    if ((unsigned int)state < 4)
        strcpy(str, gPadRequestStateNames[state]);
    else
        strcpy(str, "");
}

/* Returns the frame number of the newest DMA pad report. */
unsigned int scePadGetFrameCount(int port, int slot)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    return reports->report[index].frame;
}

/* Queries an actuator capability or parameter through padman. */
int scePadInfoAct(int port, int slot, int actuator, int term)
{
    gPadRpcBuffer.command = PAD_RPC_INFO_ACT;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    gPadRpcBuffer.word3 = actuator;
    gPadRpcBuffer.word4 = term;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoAct: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word5;
}

/* Queries one entry of the pad button-combination information. */
int scePadInfoComb(int port, int slot, int list, int offset)
{
    gPadRpcBuffer.command = PAD_RPC_INFO_COMB;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    gPadRpcBuffer.word3 = list;
    gPadRpcBuffer.word4 = offset;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoComb: rpc error\n");
        return -1;
    }
    return gPadRpcBuffer.word5;
}

/* Queries a pad mode or mode-list entry through padman. */
int scePadInfoMode(int port, int slot, int mode, int offset)
{
    gPadRpcBuffer.command = PAD_RPC_INFO_MODE;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    gPadRpcBuffer.word3 = mode;
    gPadRpcBuffer.word4 = offset;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoMode: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word5;
}

/* Sets the pad main mode and lock flag, marking the request busy when accepted. */
int scePadSetMainMode(int port, int slot, int mode, int lock)
{
    gPadRpcBuffer.command = PAD_RPC_SET_MAIN_MODE;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    gPadRpcBuffer.word3 = mode;
    gPadRpcBuffer.word4 = lock;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetMainMode: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer.word5 == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer.word5;
}

/* Sends six direct actuator bytes to the pad service. */
int scePadSetActDirect(int port, int slot, const unsigned char *data)
{
    int *args = (int *)&gPadRpcBuffer;
    unsigned char *direct;
    int i;

    args[0] = PAD_RPC_SET_ACT_DIRECT;
    args[1] = port;
    args[2] = slot;
    direct = (unsigned char *)&args[3];
    for (i = 0; i < 6; i++)
        direct[i] = data[i];

    if (sceSifCallRpc(&gPadRpcClients[0], 1, 0,
                      args, sizeof(gPadRpcBuffer), args, sizeof(gPadRpcBuffer), 0, 0) < 0) {
        kprintf("PadSetActDirect: rpc error\n");
        return 0;
    }
    return args[5];
}

/* Sends six actuator-alignment bytes and marks the request busy when accepted. */
int scePadSetActAlign(int port, int slot, const unsigned char *data)
{
    int *args = (int *)&gPadRpcBuffer;
    unsigned char *align;
    int i;

    args[0] = PAD_RPC_SET_ACT_ALIGN;
    args[1] = port;
    args[2] = slot;
    align = (unsigned char *)&args[3];
    for (i = 0; i < 6; i++)
        align[i] = data[i];

    if (sceSifCallRpc(&gPadRpcClients[0], 1, 0,
                      args, sizeof(gPadRpcBuffer), args, sizeof(gPadRpcBuffer), 0, 0) < 0) {
        kprintf("PadSetActAlign: rpc error\n");
        return 0;
    }
    if (args[5] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return args[5];
}

/* Returns the pad button capability mask from the RPC service. */
int scePadGetButtonMask(int port, int slot)
{
    gPadRpcBuffer.command = PAD_RPC_GET_BUTTON_MASK;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadGetButtonMask: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word3;
}

/* Sets the pad button capability mask and tracks the resulting request. */
int scePadSetButtonInfo(int port, int slot, int mask)
{
    gPadRpcBuffer.command = PAD_RPC_SET_BUTTON_INFO;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    gPadRpcBuffer.word3 = mask;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer.word4 == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer.word4;
}

/* A controller whose buttons feel the pressure has a bit for each of 18 bytes of data. */
int scePadInfoPressMode(int port, int slot)
{
    return scePadGetButtonMask(port, slot) == 0x3ffff;
}

/* One bit for each of the twelve buttons that can feel it. */
int scePadEnterPressMode(int port, int slot)
{
    return scePadSetButtonInfo(port, slot, 0xfff);
}

/* Disables the pressure-button bits. */
int scePadExitPressMode(int port, int slot)
{
    return scePadSetButtonInfo(port, slot, 0);
}

/* Sends the twelve-byte vibration reference parameter block. */
int scePadSetVrefParam(int port, int slot, const unsigned char *data)
{
    gPadRpcBuffer.command = PAD_RPC_SET_VREF_PARAM;
    gPadRpcBuffer.port = port;
    gPadRpcBuffer.slot = slot;
    memcpy(&gPadRpcBuffer.word3, data, 12);
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer.word7 == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer.word7;
}

/* Queries the number of pad ports supported by padman. */
int scePadGetPortMax(void)
{
    gPadRpcBuffer.command = PAD_RPC_GET_PORT_MAX;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word3;
}

/* Queries the number of slots supported by one pad port. */
int scePadGetSlotMax(int port)
{
    gPadRpcBuffer.command = PAD_RPC_GET_SLOT_MAX;
    gPadRpcBuffer.port = port;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer.word3;
}
