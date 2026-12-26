#include <eekernel.h>
#include "sif_internal.h"

extern unsigned char gSifRpcPackets[][64];
extern unsigned char gSifRpcReplies[][64];
extern unsigned char gSifRpcIndexedReplies[][64];

extern int iSignalSema(int);

void _request_end(void *data, void *state);
void _request_bind(void *data, void *state);
void _request_call(void *data, void *state);
void _request_rdata(void *data, void *state);

void sceSifInitRpc(unsigned int mode)
{
    struct SifRpcState *state;
    sceSifCmdHdr *init;

    if (gSifRpcReady)
        return;
    gSifRpcReady = 1;
    sceSifInitCmd();

    DI();
    state = (struct SifRpcState *)gSifRpcState;
    /* The IOP reads and writes the packets, so the EE uses them uncached. */
    state->packets = (struct SifRpcPacket *)UNCACHED_ALIAS(gSifRpcPackets);
    state->packetCount = 32;
    state->unused12 = 0;
    state->unused16 = 0;
    state->replies = (struct SifRpcReply *)UNCACHED_ALIAS(gSifRpcReplies);
    state->replyCount = 32;
    state->indexedReplies = (struct SifRpcReply *)UNCACHED_ALIAS(gSifRpcIndexedReplies);
    state->indexedCount = 32;
    state->replyIndex = 0;
    state->nextId = 1;

    sceSifAddCmdHandler(RPC_COMMAND_END, _request_end, state);
    sceSifAddCmdHandler(RPC_COMMAND_BIND, _request_bind, state);
    sceSifAddCmdHandler(RPC_COMMAND_CALL, _request_call, state);
    sceSifAddCmdHandler(RPC_COMMAND_OTHER_DATA, _request_rdata, state);
    EI();

    if (sceSifGetReg(SIF_KERNEL_RPC_READY))
        return;

    /* This one packet is written through the cache. */
    init = (sceSifCmdHdr *)gSifRpcPackets[1];
    init->opt = 1;
    sceSifSendCmd(SIF_CMDC_INIT_CMD, init, sizeof(*init), 0, 0, 0);
    while (!sceSifGetSreg(0))
        ;
    sceSifSetReg(SIF_KERNEL_RPC_READY, 1);
}

/* Declared int, but returns no value. */
int sceSifExitRpc(void)
{
    sceSifExitCmd();
    gSifRpcReady = 0;
}

struct SifRpcPacket *_sceRpcGetPacket(struct SifRpcState *state)
{
    struct SifRpcPacket *packet;
    int i;
    unsigned int id;

    DI();
    packet = state->packets;
    for (i = 0; i < state->packetCount; ++i, ++packet) {
        if (!(packet->flags & RPC_PACKET_USED)) {
            packet->flags = ((unsigned int)i << 16) | RPC_PACKET_INDEXED | RPC_PACKET_USED;
            /* The number 1 is left out when the counter wraps. */
            if (++state->nextId == 1)
                id = state->nextId++;
            else
                id = state->nextId;
            packet->id = id;
            packet->self = packet;
            EI();
            return packet;
        }
    }
    EI();
    return 0;
}

void _sceRpcFreePacket(struct SifRpcPacket *packet)
{
    packet->flags &= ~RPC_PACKET_USED;
    packet->id = 0;
}

/* The replies are used in turn. */
struct SifRpcReply *_sceRpcGetFPacket(struct SifRpcState *state)
{
    state->replyIndex %= state->replyCount;
    return &state->replies[state->replyIndex++];
}

struct SifRpcReply *_sceRpcGetFPacket2(struct SifRpcState *state, int index)
{
    if (index < 0 || index >= state->indexedCount)
        return _sceRpcGetFPacket(state);
    return &state->indexedReplies[index];
}

/* The answer to one of the client's packets has arrived. */
void _request_end(void *data, void *state)
{
    struct SifRpcReply *packet = data;
    sceSifClientData *client;
    sceSifRpcData *rpc;

    switch (packet->command) {
    case RPC_COMMAND_CALL:
        client = (sceSifClientData *)packet->client;
        if (client->func)
            client->func(client->para);
        break;
    case RPC_COMMAND_BIND:
        client = (sceSifClientData *)packet->client;
        client->serve = packet->body.bind.server;
        client->buff = packet->body.bind.buffer;
        client->cbuff = packet->body.bind.callbackBuffer;
        break;
    case RPC_COMMAND_OTHER_DATA:
        break;
    }
    rpc = packet->client;
    if (rpc->tid >= 0)
        iSignalSema(rpc->tid);
    _sceRpcFreePacket((struct SifRpcPacket *)rpc->paddr);
    rpc->paddr = 0;
}

void _request_rdata(void *data, void *state)
{
    struct SifRpcPacket *request = data;
    struct SifRpcReply *reply = _sceRpcGetFPacket((struct SifRpcState *)state);

    reply->request = request->self;
    reply->client = request->client;
    reply->command = RPC_COMMAND_OTHER_DATA;
    isceSifSendCmd(RPC_COMMAND_END, reply, sizeof(*reply),
                   request->body.otherData.src, request->body.otherData.dest,
                   request->body.otherData.size);
}

int sceSifGetOtherData(sceSifReceiveData *receive, void *src, void *dest, int size,
                       unsigned int mode)
{
    struct SifRpcPacket *packet;
    struct SemaParam sema;

    packet = _sceRpcGetPacket((struct SifRpcState *)gSifRpcState);
    if (!packet)
        return -SIF_RPCE_GETP;
    receive->rpcd.pid = packet->id;
    receive->rpcd.paddr = packet;
    packet->body.otherData.src = (unsigned char *)src;
    packet->body.otherData.dest = (unsigned char *)dest;
    packet->body.otherData.size = size;
    packet->self = packet;
    packet->client = &receive->rpcd;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        receive->rpcd.tid = CreateSema(&sema);
        if (receive->rpcd.tid < 0)
            return -SIF_RPCE_CSEMA;
        if (!sceSifSendCmd(RPC_COMMAND_OTHER_DATA, packet, sizeof(*packet), 0, 0, 0))
            return -SIF_RPCE_SENDP;
        WaitSema(receive->rpcd.tid);
        DeleteSema(receive->rpcd.tid);
    } else {
        receive->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_COMMAND_OTHER_DATA, packet, sizeof(*packet), 0, 0, 0))
            return -SIF_RPCE_SENDP;
    }
    return 0;
}

sceSifServeData *_search_svdata(unsigned int service, struct SifRpcState *state)
{
    sceSifQueueData *queue;
    sceSifServeData *server;

    for (queue = state->queues; queue; queue = queue->next) {
        for (server = queue->link; server; server = server->link) {
            if (server->command == service)
                return server;
        }
    }
    return 0;
}

void _request_bind(void *data, void *state)
{
    struct SifRpcPacket *request = data;
    struct SifRpcReply *reply = _sceRpcGetFPacket((struct SifRpcState *)state);
    sceSifServeData *server;

    reply->request = request->self;
    reply->client = request->client;
    reply->command = RPC_COMMAND_BIND;
    server = _search_svdata(request->body.service, (struct SifRpcState *)state);
    if (!server) {
        reply->body.bind.server = 0;
        reply->body.bind.buffer = 0;
        reply->body.bind.callbackBuffer = 0;
    } else {
        reply->body.bind.server = server;
        reply->body.bind.buffer = (unsigned char *)server->buff;
        reply->body.bind.callbackBuffer = (unsigned char *)server->cbuff;
    }
    isceSifSendCmd(RPC_COMMAND_END, reply, sizeof(*reply), 0, 0, 0);
}

int sceSifBindRpc(sceSifClientData *client, unsigned int command, unsigned int mode)
{
    struct SifRpcPacket *packet;
    struct SemaParam sema;

    client->command = 0;
    client->serve = 0;
    packet = _sceRpcGetPacket((struct SifRpcState *)gSifRpcState);
    if (!packet)
        return -SIF_RPCE_GETP;
    client->rpcd.pid = packet->id;
    client->rpcd.paddr = packet;
    packet->body.service = command;
    packet->self = packet;
    packet->client = &client->rpcd;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0)
            return -SIF_RPCE_CSEMA;
        if (!sceSifSendCmd(RPC_COMMAND_BIND, packet, sizeof(*packet), 0, 0, 0))
            return -SIF_RPCE_SENDP;
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    } else {
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_COMMAND_BIND, packet, sizeof(*packet), 0, 0, 0))
            return -SIF_RPCE_SENDP;
    }
    return 0;
}
