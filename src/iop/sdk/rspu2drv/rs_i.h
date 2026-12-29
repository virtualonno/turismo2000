#ifndef RS_I_H
#define RS_I_H

typedef struct {
    int mode;
    int voice_bit;
    int status;
    int opt;
} SpuEECBData;

#define sce_SPU_DEV   0x80000601
#define sce_SPUST_DEV 0x80000602
#define sce_SPUST_CB  0x80000603

#endif /* RS_I_H */
