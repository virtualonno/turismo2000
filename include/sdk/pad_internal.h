#ifndef PAD_INTERNAL_H
#define PAD_INTERNAL_H

/* Records, variables and commands of libpad, whose routines are in two units. */

#include <sifrpc.h>

/* The services of padman.irx. Only the first one is called. */
#define PAD_SERVICE_COMMAND     0x8000010f
#define PAD_SERVICE_UNUSED      0x8000011f

/* The first word of a request. The others are its arguments, then its result. */
enum {
    PAD_RPC_INIT = 0x100,
    PAD_RPC_PORT_OPEN = 0x80000100,
    PAD_RPC_INFO_ACT = 0x80000102,
    PAD_RPC_INFO_COMB,
    PAD_RPC_INFO_MODE,
    PAD_RPC_SET_MAIN_MODE,
    PAD_RPC_SET_ACT_DIRECT,
    PAD_RPC_SET_ACT_ALIGN,
    PAD_RPC_GET_BUTTON_MASK,
    PAD_RPC_SET_BUTTON_INFO,
    PAD_RPC_SET_VREF_PARAM,
    PAD_RPC_GET_PORT_MAX,
    PAD_RPC_GET_SLOT_MAX,
    PAD_RPC_PORT_CLOSE,
    PAD_RPC_END
};

/* What the IOP writes for each frame, by turns into the two reports of a slot. The library's
   own name for it is tPadDma. */
struct PadReport {
    unsigned int frame;
    unsigned char state;
    unsigned char request;              /* state of the last request */
    unsigned short unused6;             /* cleared, never read */
    unsigned char data[32];
    int length;                         /* of the data */
    unsigned char unused44[84];
};

struct PadReportPair {
    struct PadReport report[2];
};

struct PadSlot {
    int open;
    int unused4[2];                     /* cleared, never read */
    struct PadReportPair *reports;      /* the buffer that scePadPortOpen got */
};

extern int gPadInitialized;
extern const char *gPadStateNames[8];
extern const char *gPadRequestStateNames[3];

/* Sends the buffer and gets it back with the result. */
#define CALL_PAD_SERVICE() \
    sceSifCallRpc(&gPadRpcClients[0], 1, 0, &gPadRpcBuffer, sizeof(gPadRpcBuffer), \
                  &gPadRpcBuffer, sizeof(gPadRpcBuffer), 0, 0)

int scePadInit2(int mode);
int scePadSetReqState(int port, int slot, int state);

typedef struct PadRpcBuffer {
    int command;
    int port;
    int slot;
    union {
        int result;
        struct {
            int result;
            int reportBuffer;
        } portOpen;
        struct {
            int actuator;
            int term;
            int result;
        } infoAct;
        struct {
            int list;
            int offset;
            int result;
        } infoComb;
        struct {
            int mode;
            int offset;
            int result;
        } infoMode;
        struct {
            int mode;
            int lock;
            int result;
        } setMainMode;
        struct {
            int mask;
            int result;
        } setButtonInfo;
        struct {
            unsigned char data[16];
            int result;
        } setVrefParam;
        int payload[29];
    } body;
} PadRpcBuffer;

#endif
