#include "iop/sio2man.h"
#include "iop/types.h"
#include "padman.h"

typedef struct {
    int enable;
    int tx_size;
    int rx_size;
    u_char tx_buf[32];
    u_char rx_buf[32];
    u_int ctrl1;
    u_int ctrl2;
    u_int regdata;
    int err;
} sio2_slot_t;

typedef struct {
    int slot[4];
    int res[4];
} mtap_slot_arg_t;

typedef struct {
    u_int pad0 : 13;
    u_int err13 : 1;
    u_int pad1 : 2;
    u_int b0 : 1;
    u_int b1 : 1;
    u_int b2 : 1;
    u_int b3 : 1;
    u_int b4 : 1;
    u_int b5 : 1;
    u_int b6 : 1;
    u_int b7 : 1;
    u_int b8 : 1;
    u_int b9 : 1;
    u_int b10 : 1;
    u_int b11 : 1;
    u_int b12 : 1;
    u_int b13 : 1;
    u_int b14 : 1;
    u_int b15 : 1;
} sio2_stat6c_bits_t;

static sio2_slot_t sio2_slots[2][4];
static sio2_transfer_data_t sio2_td;
static mtap_slot_arg_t mtap_slot_arg;
static u_char sio2_in_buf[256];
static u_char sio2_out_buf[256];

static int check_stat6c(int idx, sio2_transfer_data_t *td) {
    sio2_stat6c_bits_t *s = (sio2_stat6c_bits_t *)&td->stat6c;
    int ret = 0;

    switch (idx) {
    case 0:
        ret = s->b0;
        break;
    case 1:
        ret = s->b1;
        break;
    case 2:
        ret = s->b2;
        break;
    case 3:
        ret = s->b3;
        break;
    case 4:
        ret = s->b4;
        break;
    case 5:
        ret = s->b5;
        break;
    case 6:
        ret = s->b6;
        break;
    case 7:
        ret = s->b7;
        break;
    case 8:
        ret = s->b8;
        break;
    case 9:
        ret = s->b9;
        break;
    case 10:
        ret = s->b10;
        break;
    case 11:
        ret = s->b11;
        break;
    case 12:
        ret = s->b12;
        break;
    case 13:
        ret = s->b13;
        break;
    case 14:
        ret = s->b14;
        break;
    case 15:
        ret = s->b15;
        break;
    }
    return ret;
}

void sio2tr_init(void) {
    int port, slot;

    for (port = 0; port < 2; port++) {
        for (slot = 3; slot >= 0; slot--) {
            sio2_slots[port][slot].enable = 0;
        }
    }
    sio2_td.in = sio2_in_buf;
    sio2_td.out = sio2_out_buf;
}

int sio2tr_enable(int port, int slot) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    if (slot < 0 || slot >= 4) {
        return 0;
    }
    sio2_slots[port][slot].enable = 1;
    return 1;
}

int sio2tr_disable(int port, int slot) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    if (slot < 0 || slot >= 4) {
        return 0;
    }
    sio2_slots[port][slot].enable = 0;
    return 1;
}

int sio2tr_set_enable(int port, int slot, int enable) {
    int old = sio2_slots[port][slot].enable;
    sio2_slots[port][slot].enable = enable;
    return old;
}

int sio2tr_get_enable(int port, int slot) {
    return sio2_slots[port][slot].enable;
}

static int transfer_slot(int slot) {
    int p0_active;
    int p1_active;
    int p0_idx;
    int p1_idx;
    int p0_rx_size;
    int p1_rx_size;
    int idx;
    int i;

    if (sio2_slots[0][slot].enable == 0 && sio2_slots[1][slot].enable == 0) {
        return 0;
    }

    p0_rx_size = 0;
    p1_rx_size = 0;
    p1_idx = 0;
    p0_idx = 0;
    sio2_td.in_size = 0;
    sio2_td.out_size = 0;
    sio2_td.out_dma.addr = NULL;
    sio2_td.in_dma.addr = NULL;

    mtap_slot_arg.slot[0] = -1;
    mtap_slot_arg.slot[1] = -1;
    mtap_slot_arg.slot[2] = -1;
    mtap_slot_arg.slot[3] = -1;
    idx = 0;
    if (sio2_slots[0][slot].enable == 1) {
        mtap_slot_arg.slot[0] = slot;
    }
    if (sio2_slots[1][slot].enable == 1) {
        mtap_slot_arg.slot[1] = slot;
    }
    sio2_mtap_change_slot(mtap_slot_arg.slot);

    p0_active = 0;
    if (sio2_slots[0][slot].enable == 1 && mtap_slot_arg.res[0] == 1) {
        int tx_size;
        p0_active = 1;
        p0_rx_size = sio2_slots[0][slot].rx_size;
        tx_size = sio2_slots[0][slot].tx_size;
        sio2_td.port_ctrl1[0] = sio2_slots[0][slot].ctrl1;
        sio2_td.port_ctrl2[0] = sio2_slots[0][slot].ctrl2;
        p0_idx = idx;
        sio2_td.regdata[idx++] = sio2_slots[0][slot].regdata & ~3u;
        for (i = 0; i < tx_size; i++) {
            sio2_td.in[sio2_td.in_size] = sio2_slots[0][slot].tx_buf[i];
            sio2_td.in_size++;
        }
        sio2_td.out_size += p0_rx_size;
    }

    p1_active = 0;
    if (sio2_slots[1][slot].enable == 1 && mtap_slot_arg.res[1] == 1) {
        int tx_size;
        u_int reg;
        p1_active = 1;
        p1_idx = idx++;
        p1_rx_size = sio2_slots[1][slot].rx_size;
        tx_size = sio2_slots[1][slot].tx_size;
        sio2_td.port_ctrl1[1] = sio2_slots[1][slot].ctrl1;
        sio2_td.port_ctrl2[1] = sio2_slots[1][slot].ctrl2;
        reg = (sio2_slots[1][slot].regdata & ~3u) | 1;
        sio2_td.regdata[p1_idx] = reg;
        for (i = 0; i < tx_size; i++) {
            sio2_td.in[sio2_td.in_size] = sio2_slots[1][slot].tx_buf[i];
            sio2_td.in_size++;
        }
        sio2_td.out_size += p1_rx_size;
    }

    sio2_td.regdata[idx] = 0;
    sio2_transfer(&sio2_td);
    sio2_td.out_size = 0;

    if (p0_active == 1) {
        sio2_stat6c_bits_t *s6c = (sio2_stat6c_bits_t *)&sio2_td.stat6c;
        if (s6c->err13 == 1) {
            sio2_slots[0][slot].err = 1;
        } else {
            if (check_stat6c(p0_idx, &sio2_td) == 1) {
                sio2_slots[0][slot].err = 1;
            } else {
                sio2_slots[0][slot].err = 0;
            }
            for (i = 0; i < p0_rx_size; i++) {
                sio2_slots[0][slot].rx_buf[i] = sio2_td.out[sio2_td.out_size];
                sio2_td.out_size++;
            }
        }
    }

    if (p1_active == 1) {
        sio2_stat6c_bits_t *s6c = (sio2_stat6c_bits_t *)&sio2_td.stat6c;
        if (s6c->err13 == 1) {
            sio2_slots[1][slot].err = 1;
        } else {
            if (check_stat6c(p1_idx, &sio2_td) == 1) {
                sio2_slots[1][slot].err = 1;
            } else {
                sio2_slots[1][slot].err = 0;
            }
            for (i = 0; i < p1_rx_size; i++) {
                sio2_slots[1][slot].rx_buf[i] = sio2_td.out[sio2_td.out_size];
                sio2_td.out_size++;
            }
        }
    }

    if (sio2_slots[0][slot].enable == 1 && mtap_slot_arg.res[0] != 1) {
        sio2_slots[0][slot].err = 10;
    }
    if (sio2_slots[1][slot].enable == 1 && mtap_slot_arg.res[1] != 1) {
        sio2_slots[1][slot].err = 10;
    }
    return 1;
}

int sio2tr_transfer(void) {
    int slot;

    sio2_pad_transfer_init();
    for (slot = 3; slot >= 0; slot--) {
        transfer_slot(slot);
    }
    sio2_transfer_reset();
    return 1;
}

int sio2tr_set_ctrl1(int port, int slot, u_int val) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].ctrl1 = val;
    return 1;
}

int sio2tr_set_ctrl2(int port, int slot, u_int val) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].ctrl2 = val;
    return 1;
}

int sio2tr_set_regdata(int port, int slot, u_int val) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].regdata = val;
    return 1;
}

int sio2tr_get_error(int port, int slot) {
    if (port < 0 || port >= 2) {
        return -1;
    }
    return sio2_slots[port][slot].err;
}

int sio2tr_set_tx_size(int port, int slot, int size) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].tx_size = size;
    return size;
}

int sio2tr_set_tx_buf(int port, int slot, int size, u_char *buf) {
    int i;

    if (port < 0 || port >= 2) {
        return 0;
    }
    if (size == 0) {
        size = sio2_slots[port][slot].tx_size;
    }
    for (i = 0; i < size; i++) {
        sio2_slots[port][slot].tx_buf[i] = buf[i];
    }
    return size;
}

int sio2tr_set_rx_size(int port, int slot, int size) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].rx_size = size;
    return size;
}

int sio2tr_get_rx_buf(int port, int slot, int size, u_char *buf) {
    int i;

    if (port < 0 || port >= 2) {
        return 0;
    }
    if (size == 0) {
        size = sio2_slots[port][slot].rx_size;
    }
    for (i = 0; i < size; i++) {
        buf[i] = sio2_slots[port][slot].rx_buf[i];
    }
    return size;
}