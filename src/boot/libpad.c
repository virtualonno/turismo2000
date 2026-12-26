#include "ee_kernel_calls.h"
#include <sifcmd.h>
#include <libpad.h>
#include "c_library.h"
#include "pad_internal.h"

extern const char *gPadStateNames[];
extern const char *gPadRequestStateNames[];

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
