#include "ee_kernel_calls.h"
#include <sifcmd.h>
#include <libpad.h>
#include "c_library.h"
#include "pad_internal.h"

int gPadInitialized = 0;
static sceSifClientData gPadRpcClients[2] __attribute__((aligned(16)));
static struct PadSlot gPadSlots[2][8];
static int gPadRpcBuffer[32] __attribute__((aligned(16)));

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
    gPadRpcBuffer[0] = PAD_RPC_INIT;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadPortInit: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int scePadEnd(void)
{
    int result;

    gPadRpcBuffer[0] = PAD_RPC_END;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadClose: rpc error\n");
        return 0;
    }
    result = gPadRpcBuffer[3];
    if (result == 1)
        gPadInitialized = 0;
    return result;
}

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
    gPadRpcBuffer[0] = PAD_RPC_PORT_OPEN;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[4] = (int)addr;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadPortOpen: rpc error\n");
        return 0;
    }
    gPadSlots[port][slot].open = 1;
    gPadSlots[port][slot].reports = (struct PadReportPair *)addr;
    return gPadRpcBuffer[3];
}

int scePadPortClose(int port, int slot)
{
    gPadRpcBuffer[0] = PAD_RPC_PORT_CLOSE;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadPortClose: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int scePadRead(int port, int slot, unsigned char *data)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    memcpy(data, reports->report[index].data, reports->report[index].length);
    return reports->report[index].length;
}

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

void scePadStateIntToStr(int state, char *str)
{
    if ((unsigned int)state < 8)
        strcpy(str, gPadStateNames[state]);
    else
        strcpy(str, "");
}

int scePadSetReqState(int port, int slot, int state)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    reports->report[index].request = state;
    return 1;
}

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

void scePadReqIntToStr(int state, char *str)
{
    if ((unsigned int)state < 4)
        strcpy(str, gPadRequestStateNames[state]);
    else
        strcpy(str, "");
}

unsigned int scePadGetFrameCount(int port, int slot)
{
    struct PadReportPair *reports = gPadSlots[port][slot].reports;
    int index;

    sceSifWriteBackDCache(reports, sizeof(*reports));
    index = reports->report[0].frame < reports->report[1].frame;
    return reports->report[index].frame;
}

int scePadInfoAct(int port, int slot, int actuator, int term)
{
    gPadRpcBuffer[0] = PAD_RPC_INFO_ACT;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = actuator;
    gPadRpcBuffer[4] = term;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoAct: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[5];
}

int scePadInfoComb(int port, int slot, int list, int offset)
{
    gPadRpcBuffer[0] = PAD_RPC_INFO_COMB;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = list;
    gPadRpcBuffer[4] = offset;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoComb: rpc error\n");
        return -1;
    }
    return gPadRpcBuffer[5];
}

int scePadInfoMode(int port, int slot, int mode, int offset)
{
    gPadRpcBuffer[0] = PAD_RPC_INFO_MODE;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = mode;
    gPadRpcBuffer[4] = offset;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoMode: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[5];
}

int scePadSetMainMode(int port, int slot, int mode, int lock)
{
    gPadRpcBuffer[0] = PAD_RPC_SET_MAIN_MODE;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = mode;
    gPadRpcBuffer[4] = lock;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetMainMode: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer[5] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer[5];
}

int scePadSetActDirect(int port, int slot, const unsigned char *data)
{
    int *args = gPadRpcBuffer;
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

int scePadSetActAlign(int port, int slot, const unsigned char *data)
{
    int *args = gPadRpcBuffer;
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

int scePadGetButtonMask(int port, int slot)
{
    gPadRpcBuffer[0] = PAD_RPC_GET_BUTTON_MASK;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadGetButtonMask: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int scePadSetButtonInfo(int port, int slot, int mask)
{
    gPadRpcBuffer[0] = PAD_RPC_SET_BUTTON_INFO;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = mask;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer[4] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer[4];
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

int scePadExitPressMode(int port, int slot)
{
    return scePadSetButtonInfo(port, slot, 0);
}

int scePadSetVrefParam(int port, int slot, const unsigned char *data)
{
    gPadRpcBuffer[0] = PAD_RPC_SET_VREF_PARAM;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    memcpy(&gPadRpcBuffer[3], data, 12);
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer[7] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer[7];
}

int scePadGetPortMax(void)
{
    gPadRpcBuffer[0] = PAD_RPC_GET_PORT_MAX;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int scePadGetSlotMax(int port)
{
    gPadRpcBuffer[0] = PAD_RPC_GET_SLOT_MAX;
    gPadRpcBuffer[1] = port;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}
