#include <eekernel.h>
#include "ee_kernel_calls.h"
#include "sif_internal.h"

static struct SifRpcPacket gSifRpcPackets[32] __attribute__((aligned(64)));
static struct SifRpcReply gSifRpcReplies[32] __attribute__((aligned(64)));
static struct SifRpcReply gSifRpcIndexedReplies[32] __attribute__((aligned(64)));
static struct SifRpcState gSifRpcState __attribute__((aligned(64)));

int gSifRpcReady __attribute__((section(".data"))) = 0;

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
    state = &gSifRpcState;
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
    init = (sceSifCmdHdr *)&gSifRpcPackets[1];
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

    packet = _sceRpcGetPacket(&gSifRpcState);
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
    /* A failed bind is represented by an all-null server descriptor. */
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
    packet = _sceRpcGetPacket(&gSifRpcState);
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

/* Handles the call of a function that the EE serves: puts the server into its queue's list and
   wakes the queue's thread. */
void _request_call(void *data, void *state)
{
    volatile struct SifRpcPacket *packet = data;
    sceSifServeData *server = packet->body.call.server;
    sceSifQueueData *queue = server->base;
    struct SifRpcPacket *address;
    sceSifRpcData *client;

    if (!queue->start) {
        queue->start = server;
        queue->end = server;
    } else {
        queue->end->link = server;
        queue->end = server;
    }
    address = packet->self;
    client = packet->client;
    server->paddr = address;
    server->client = client;
    server->fno = packet->body.call.command;
    server->size = packet->body.call.sendSize;
    server->receive = packet->body.call.recv;
    server->rsize = packet->body.call.recvSize;
    server->rmode = packet->body.call.reply;
    server->rid = packet->flags;
    if (queue->key >= 0 && !queue->active)
        iWakeupThread(queue->key);
}

int sceSifCallRpc(sceSifClientData *client, unsigned int command, unsigned int mode,
                  void *send, int sendSize, void *recv, int recvSize,
                  sceSifEndFunc end, void *arg)
{
    struct SifRpcPacket *packet;
    struct SemaParam sema;

    packet = _sceRpcGetPacket(&gSifRpcState);
    if (!packet)
        return -SIF_RPCE_GETP;
    client->rpcd.pid = packet->id;
    client->rpcd.paddr = packet;
    client->func = end;
    client->para = arg;
    packet->body.call.command = command;
    packet->body.call.sendSize = sendSize;
    packet->body.call.recv = (unsigned int *)recv;
    packet->body.call.recvSize = recvSize;
    packet->self = packet;
    packet->body.call.server = client->serve;
    packet->client = client;
    if (!(mode & SIF_RPCM_NOWBDC)) {
        if (sendSize > 0)
            sceSifWriteBackDCache(send, sendSize);
        if (recvSize > 0 && send != recv)
            sceSifWriteBackDCache(recv, recvSize);
    }
    if (mode & SIF_RPCM_NOWAIT) {
        if (!end)
            packet->body.call.reply = 0;
        else
            packet->body.call.reply = 1;
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_COMMAND_CALL, packet, sizeof(*packet),
                           send, client->buff, sendSize))
            return -SIF_RPCE_SENDP;
    } else {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0)
            return -SIF_RPCE_CSEMA;
        packet->body.call.reply = 1;
        if (!sceSifSendCmd(RPC_COMMAND_CALL, packet, sizeof(*packet),
                           send, client->buff, sendSize))
            return -SIF_RPCE_SENDP;
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    }
    return 0;
}

int sceSifCheckStatRpc(sceSifRpcData *rpc)
{
    struct SifRpcPacket *packet = rpc->paddr;

    if (!packet || rpc->pid != packet->id || !(packet->flags & RPC_PACKET_USED))
        return 0;
    return 1;
}

void sceSifSetRpcQueue(sceSifQueueData *queue, int key)
{
    struct SifRpcState *state;
    sceSifQueueData *tail;

    DI();
    state = &gSifRpcState;
    queue->key = key;
    queue->active = 0;
    queue->link = 0;
    queue->start = 0;
    queue->end = 0;
    queue->next = 0;
    tail = state->queues;
    if (!tail)
        state->queues = queue;
    else {
        while (tail->next)
            tail = tail->next;
        tail->next = queue;
    }
    EI();
}

void sceSifRegisterRpc(sceSifServeData *server, unsigned int command, sceSifRpcFunc func,
                       void *buff, sceSifRpcFunc cfunc, void *cbuff, sceSifQueueData *queue)
{
    sceSifServeData *tail;

    DI();
    server->command = command;
    server->func = func;
    server->buff = buff;
    server->cfunc = cfunc;
    server->cbuff = cbuff;
    server->next = 0;
    server->link = 0;
    server->base = queue;
    if (!queue->link)
        queue->link = server;
    else {
        for (tail = queue->link; tail->link; tail = tail->link)
            ;
        tail->link = server;
    }
    EI();
}

/* Removes server from queue and returns the head or preceding node examined. */
sceSifServeData *sceSifRemoveRpc(sceSifServeData *server, sceSifQueueData *queue)
{
    sceSifServeData *previous;

    DI();
    previous = queue->link;
    if (previous == server)
        queue->link = previous->link;
    else {
        while (previous) {
            if (previous->link == server) {
                previous->link = server->link;
                break;
            }
            previous = previous->link;
        }
    }
    EI();
    return previous;
}

/* Removes queue from the global list and returns the head or preceding node examined. */
sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *queue)
{
    struct SifRpcState *state;
    sceSifQueueData *previous;

    DI();
    state = &gSifRpcState;
    previous = state->queues;
    if (previous == queue)
        state->queues = previous->next;
    else {
        while (previous) {
            if (previous->next == queue) {
                previous->next = queue->next;
                break;
            }
            previous = previous->next;
        }
    }
    EI();
    return previous;
}

sceSifServeData *sceSifGetNextRequest(sceSifQueueData *queue)
{
    sceSifServeData *request;

    DI();
    request = queue->start;
    if (!request)
        queue->active = 0;
    else {
        queue->active = 1;
        queue->start = request->next;
    }
    EI();
    return request;
}

void sceSifExecRequest(sceSifServeData *server)
{
    struct SifRpcReply *packet;
    sceSifDmaData dma[2];
    int count, delay;
    int size = 0;
    unsigned int rid, transfer;
    unsigned char *result;

    result = (unsigned char *)server->func(server->fno, server->buff, server->size);
    /* A null handler result suppresses the reply payload even if rsize is set. */
    if (result)
        size = server->rsize;
    if (server->size > 0)
        sceSifWriteBackDCache(server->buff, server->size);
    if (size > 0)
        sceSifWriteBackDCache(result, size);

    rid = server->rid;
    DI();
    if (rid & RPC_PACKET_INDEXED)
        packet = _sceRpcGetFPacket2(&gSifRpcState, rid >> 16);
    else
        packet = _sceRpcGetFPacket(&gSifRpcState);
    EI();

    packet->command = RPC_COMMAND_CALL;
    packet->client = (sceSifRpcData *)server->client;
    if (server->rmode) {
        while (!sceSifSendCmd(RPC_COMMAND_END, packet, sizeof(*packet), result,
                              server->receive, size))
            ;
    } else {
        packet->id = 0;
        packet->flags = 0;
        count = 0;
        if (size > 0) {
            dma[count].data = (unsigned int)result;
            dma[count].addr = (unsigned int)server->receive;
            dma[count].size = size;
            dma[count].mode = 0;
            ++count;
        }
        dma[count].data = (unsigned int)packet;
        dma[count].addr = (unsigned int)server->paddr;
        dma[count].size = sizeof(*packet);
        dma[count].mode = 0;
        ++count;

        do {
            transfer = sceSifSetDma(dma, count);
            if (transfer)
                break;
            delay = SIF_RPC_RETRY_DELAY;
            while (delay--)
                ;
        } while (!transfer);
    }
}

void sceSifRpcLoop(sceSifQueueData *queue)
{
    sceSifServeData *request;

    for (;;) {
        while ((request = sceSifGetNextRequest(queue)) != 0)
            sceSifExecRequest(request);
        SleepThread();
    }
}
