#ifndef _IOP_SIFRPC_H
#define _IOP_SIFRPC_H

typedef struct _sif_rpc_data {
    void *paddr;
    unsigned int pid;
    int tid;
    unsigned int mode;
} sceSifRpcData;

typedef void (*sceSifEndFunc)(void *);

typedef struct _sif_client_data {
    struct _sif_rpc_data rpcd;
    unsigned int command;
    void *buff;
    void *cbuff;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
} sceSifClientData;

typedef void *(*sceSifRpcFunc)(unsigned int, void *, int);

typedef struct _sif_serve_data {
    unsigned int command;
    sceSifRpcFunc func;
    void *buff;
    int size;
    sceSifRpcFunc cfunc;
    void *cbuff;
    int csize;
    sceSifClientData *client;
    void *paddr;
    unsigned int fno;
    void *receive;
    int rsize;
    int rmode;
    unsigned int rid;
    struct _sif_serve_data *link;
    struct _sif_serve_data *next;
    struct _sif_queue_data *base;
} sceSifServeData;

typedef struct _sif_queue_data {
    int key;
    int active;
    struct _sif_serve_data *link;
    struct _sif_serve_data *start;
    struct _sif_serve_data *end;
    struct _sif_queue_data *next;
} sceSifQueueData;

extern void sceSifInitRpc(unsigned int mode);
extern int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
extern int sceSifCallRpc(sceSifClientData *client, unsigned int rpc_number,
                         unsigned int mode, void *send, int ssize,
                         void *receive, int rsize, sceSifEndFunc end_function,
                         void *end_param);
extern void sceSifSetRpcQueue(sceSifQueueData *qd, int thread_id);
extern void sceSifRegisterRpc(sceSifServeData *sd, unsigned int id,
                              sceSifRpcFunc func, void *buff,
                              sceSifRpcFunc cfunc, void *cbuff,
                              sceSifQueueData *qd);
extern void sceSifRpcLoop(sceSifQueueData *qd);

#endif /* _IOP_SIFRPC_H */
