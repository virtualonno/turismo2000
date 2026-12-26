#include "sif_internal.h"

extern int iWakeupThread(int);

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
