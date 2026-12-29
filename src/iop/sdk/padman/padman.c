#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/sif.h"
#include "iop/sio2man.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "iop/thevent.h"
#include "iop/types.h"
#include "iop/vblank.h"
#include "padman.h"

char padman_version_tag[16] = "PsIIpadman  14";

MODULE_ID("padman", 0x0104);

extern struct export_table _exp_padman;

#define DPRINTF(x) do {} while (0)

#define EF_EXIT_THREAD  0x1000
#define EF_UPDATE_PAD   0x0001
#define EF_QUERY_PAD    0x0002
#define EF_SET_MAINMODE 0x0008
#define EF_SET_ACTALIGN 0x0010
#define EF_SET_BTNINFO  0x0020
#define EF_SET_VREF     0x0040
#define EF_SIO2_READY   0x0080
#define EF_SIO2_DONE    0x0100
#define EF_CMD_DONE     0x0200
#define EF_CLOSE_DONE   0x0400

#define TASK_NONE         0
#define TASK_UPDATE_PAD   1
#define TASK_QUERY_PAD    2
#define TASK_CLOSE_PORT   3
#define TASK_SET_MAINMODE 4
#define TASK_SET_ACTALIGN 5
#define TASK_SET_BTNINFO  6
#define TASK_SET_VREF     7

typedef struct {
    u_int frame;
    u_char state;
    u_char req_state;
    u_short ok;
    u_char data[32];
    u_int length;
    u_char current_task;
    u_char mode_config;
    u_char model;
    u_char stat70bit;
    u_char find_pad_retries;
    u_char pad[79];
} pad_ee_data_t;

typedef struct {
    u_char pad_00;
    u_char mode_config;
    u_char mode_cur_id;
    u_char model;
    u_char num_modes;
    u_char mode_cur_offs;
    u_char num_actuators;
    u_char num_act_combos;
    u_char act_data[4][4];
    u_char comb_data[4][4];
    u_short mode_table[4];
    u_char button_info[4];
    u_char button_mask[4];
    u_char vref_param[12];
    u_short pad_44;
    u_short press_mode;
    u_char in_buf[32];
    u_char out_buf[32];
    u_char button_status[32];
    int button_data_ready;
    u_char mode_offs;
    u_char mode_lock;
    u_char act_dir_data[8];
    short act_dir_size;
    u_char act_align_data[8];
    u_short state;
    u_short req_state;
    u_int frame;
    u_int ee_addr;
    u_int find_pad_retries;
    int update_thid;
    int query_thid;
    int unused_thid;
    int set_main_mode_thid;
    int set_act_align_thid;
    int set_btn_info_thid;
    int set_vref_param_thid;
    int ef;
    short port;
    short slot;
    u_int current_task;
    u_int run_task;
    int task_thid;
    int stat70bit;
    int unused_104;
    pad_ee_data_t ee_data;
} pad_state_t;

typedef struct {
    volatile int ready;
    volatile int busy;
    volatile int update_thid;
    volatile int main_thid;
} pad_vblank_run_t;

typedef struct {
    volatile int end_flag;
    volatile int ef;
    pad_vblank_run_t run;
    int reserved;
} pad_vblank_ctx_t;

static int dma_retry_cnt = 0;
static int dma_id = 0;

static pad_state_t pad_states[2][8];
static int open_ports[2];
static pad_vblank_ctx_t vblank_ctx;

static void wait_event_or_exit(int ef, u_long bitpattern, int mode, u_long *res) {
    struct ThreadInfo info;
    u_long respat;

    (void)mode;
    (void)res;
    WaitEventFlag(ef, bitpattern | EF_EXIT_THREAD, WEF_OR, &respat);
    if (respat & EF_EXIT_THREAD) {
        ReferThreadStatus(TH_SELF, &info);
        SetEventFlag(ef, EF_EXIT_THREAD);
        ExitThread();
    }
    ClearEventFlag(ef, ~bitpattern);
}

static int check_main_threads_dormant(pad_vblank_ctx_t *ctx) {
    struct ThreadInfo info;
    int count = 0;

    if (ReferThreadStatus(ctx->run.update_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(ctx->run.main_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    return count <= 0;
}

static void delete_main_threads(pad_vblank_ctx_t *ctx) {
    DeleteThread(ctx->run.update_thid);
    DeleteThread(ctx->run.main_thid);
    DeleteEventFlag(ctx->ef);
}

static int check_pad_threads_dormant(pad_state_t *pad) {
    struct ThreadInfo info;
    int count = 0;

    if (ReferThreadStatus(pad->update_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->query_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_main_mode_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_act_align_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_btn_info_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_vref_param_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    return count <= 0;
}

static void delete_pad_threads(pad_state_t *pad) {
    DeleteThread(pad->update_thid);
    DeleteThread(pad->query_thid);
    DeleteThread(pad->set_main_mode_thid);
    DeleteThread(pad->set_act_align_thid);
    DeleteThread(pad->set_btn_info_thid);
    DeleteThread(pad->set_vref_param_thid);
    DeleteEventFlag(pad->ef);
}

static void send_ee_dma(void) {
    sceSifDmaData dma_data[16];
    int oldstat = 0;
    int dma_cnt = 0;
    int port, slot;

    dma_retry_cnt++;
    if (sceSifDmaStat(dma_id) >= 0) {
        if (dma_retry_cnt > 120) {
            dma_retry_cnt = 0;
        }
        return;
    }

    {
        int ret;

        for (port = 0; port < 2; port++) {
            for (slot = 0; slot < 8; slot++) {
                int *open_slot = &open_ports[port];
                if ((*open_slot >> slot) & 1) {
                    pad_state_t *pad = &pad_states[port][slot];
                    pad_ee_data_t *ee = &pad->ee_data;
                    u_int frame;
                    int buf_idx;

                    frame = pad->frame;
                    ee->frame = frame;
                    pad->frame = frame + 1;
                    ee->state = (u_char)pad->state;
                    ee->ok = (u_short)pad->button_data_ready;
                    ee->req_state = (u_char)pad->req_state;
                    ee->current_task = (u_char)pad->current_task;
                    ee->mode_config = pad->mode_config;
                    ee->model = pad->model;
                    ee->stat70bit = (u_char)pad->stat70bit;
                    ee->find_pad_retries = (u_char)pad->find_pad_retries;
                    buf_idx = frame & 1;

                    if (pad->button_data_ready == 1) {
                        ee->length = padReadData(port, slot, ee->data);
                    } else {
                        ee->length = 0;
                    }

                    dma_data[dma_cnt].addr = pad->ee_addr;
                    if (buf_idx != 0) {
                        dma_data[dma_cnt].addr += 128;
                    }
                    dma_data[dma_cnt].data = (u_int)ee;
                    dma_data[dma_cnt].size = 128;
                    dma_data[dma_cnt].mode = 0;
                    dma_cnt++;
                }
            }
        }

        CpuSuspendIntr(&oldstat);
        ret = sceSifSetDma(dma_data, dma_cnt);
        CpuResumeIntr(oldstat);
        dma_id = ret;
        if (ret != 0) {
            return;
        }
    }

    if (dma_retry_cnt > 120) {
        dma_retry_cnt = 0;
    }
}

static void shift_rx_buf(u_char *buf) {
    u_char tmp[32];
    int i;

    for (i = 0; i < 32; i++) {
        tmp[i] = buf[i];
    }
    buf[0] = 0xff;
    for (i = 1; i < 32; i++) {
        buf[i] = tmp[i - 1];
    }
}

static int vblank_start(void *arg) {
    pad_vblank_ctx_t *ctx = (pad_vblank_ctx_t *)arg;

    if (ctx->run.ready == 1 && ctx->run.busy == 0) {
        iSetEventFlag(ctx->ef, 1);
    }
    if (ctx->end_flag == 1 && check_main_threads_dormant(ctx) == 1) {
        iSetEventFlag(ctx->ef, 8);
    }
    return 1;
}

static void sio2_transfer_thread(void *arg) {
    (void)arg;
    for (;;) {
        wait_event_or_exit(vblank_ctx.ef, 2, WEF_CLEAR, NULL);
        sio2tr_transfer();
        SetEventFlag(vblank_ctx.ef, 4);
    }
}

static void main_update_thread(void *arg) {
    int port, slot;

    (void)arg;
    for (;;) {
        wait_event_or_exit(vblank_ctx.ef, 1, WEF_CLEAR, NULL);
        vblank_ctx.run.busy = 1;

        for (port = 0; port < 2; port++) {
            int *open_slot = &open_ports[port];
            for (slot = 0; slot < 8; slot++) {
                sio2tr_set_enable(port, slot, 0);
                if ((*open_slot >> slot) & 1) {
                    pad_state_t *pad = &pad_states[port][slot];

                    if (pad->run_task != 0) {
                        if (pad->run_task == TASK_CLOSE_PORT) {
                            pad->current_task = pad->run_task;
                            pad->run_task = TASK_NONE;
                            pad->req_state = 2;
                            SetEventFlag(pad->ef, EF_EXIT_THREAD);
                        } else if (pad->current_task == TASK_UPDATE_PAD) {
                            StartThread(pad->task_thid, NULL);
                            pad->current_task = pad->run_task;
                            pad->run_task = TASK_NONE;
                            pad->req_state = 2;
                        } else {
                            pad->run_task = TASK_NONE;
                            pad->req_state = 1;
                        }
                    }

                    switch (pad->current_task) {
                    case TASK_UPDATE_PAD:
                        SetEventFlag(pad->ef, EF_UPDATE_PAD);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_QUERY_PAD:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_QUERY_PAD);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_CLOSE_PORT:
                        pad->button_data_ready = 0;
                        if (check_pad_threads_dormant(pad) == 1) {
                            pad->current_task = TASK_NONE;
                            pad->req_state = 0;
                            *open_slot ^= (1 << slot);
                            SetEventFlag(pad->ef, EF_CLOSE_DONE);
                        }
                        break;
                    case TASK_SET_MAINMODE:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_MAINMODE);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_SET_ACTALIGN:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_ACTALIGN);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_SET_BTNINFO:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_BTNINFO);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_SET_VREF:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_VREF);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    }
                }
            }
        }

        SetEventFlag(vblank_ctx.ef, 2);
        wait_event_or_exit(vblank_ctx.ef, 4, WEF_CLEAR, NULL);
        send_ee_dma();

        for (port = 0; port < 2; port++) {
            for (slot = 0; slot < 8; slot++) {
                pad_state_t *pad = &pad_states[port][slot];
                DPRINTF((""));
                if (sio2tr_get_enable(port, slot) == 1) {
                    SetEventFlag(pad->ef, EF_SIO2_DONE);
                    WaitEventFlag(pad->ef, EF_CMD_DONE, WEF_CLEAR, NULL);
                }
            }
        }

        vblank_ctx.run.busy = 0;
        sio2_mtap_update_slots();
    }
}

static int find_pad_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0));

    sio2cmd_set_read_data(0, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] != 0 && sio2cmd_check_id(pad->out_buf[1]) == 1) {
            int id = pad->out_buf[1];
            if (id != 0 && sio2cmd_check_id(id) == 1) {
                pad->mode_cur_id = id;
                res = 1;
            }
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int enter_config_cmd(u_char id, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(id, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(id, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(id));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(id));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(id));

    sio2cmd_set_enter_config(id, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int exit_config_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_exit_config(0xf3, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_main_mode_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_main_mode(0xf3, pad->in_buf);
    pad->in_buf[3] = pad->mode_offs;
    pad->in_buf[4] = pad->mode_lock;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_act_align_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;
    int i;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_act_align(0xf3, pad->in_buf);
    for (i = 0; i < 6; i++) {
        pad->in_buf[i + 3] = pad->act_align_data[i];
    }
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_model_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_model(0xf3, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->model = pad->out_buf[3];
            pad->num_modes = pad->out_buf[4];
            pad->mode_cur_offs = pad->out_buf[5];
            pad->num_actuators = pad->out_buf[6];
            pad->num_act_combos = pad->out_buf[7];
            if (pad->num_actuators >= 4) {
                pad->num_actuators = 4;
            }
            if (pad->num_act_combos >= 4) {
                pad->num_act_combos = 4;
            }
            if (pad->num_modes >= 4) {
                pad->num_modes = 4;
            }
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_act_cmd(int actno, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_act(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)actno;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->act_data[actno][0] = pad->out_buf[5];
            pad->act_data[actno][1] = pad->out_buf[6];
            pad->act_data[actno][2] = pad->out_buf[7];
            pad->act_data[actno][3] = pad->out_buf[8];
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_comb_cmd(int combno, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_comb(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)combno;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->comb_data[combno][0] = pad->out_buf[5];
            pad->comb_data[combno][1] = pad->out_buf[6];
            pad->comb_data[combno][2] = pad->out_buf[7];
            pad->comb_data[combno][3] = pad->out_buf[8];
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_mode_cmd(int modeno, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_mode(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)modeno;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->mode_table[modeno] = (pad->out_buf[5] << 8) + pad->out_buf[6];
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_vref_param_cmd(int idx, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, 9);
    sio2tr_set_rx_size(port, slot, 9);

    sio2cmd_set_vref_param(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)idx;
    pad->in_buf[4] = pad->vref_param[idx];
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_button_mask_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_button_mask(0xf3, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[8] == 0x5a) {
            pad->button_mask[0] = pad->out_buf[3];
            pad->button_mask[1] = pad->out_buf[4];
            pad->button_mask[2] = pad->out_buf[5];
            pad->button_mask[3] = pad->out_buf[6];
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_button_info_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;
    int i;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_button_info(0xf3, pad->in_buf);
    for (i = 0; i < 4; i++) {
        pad->in_buf[i + 3] = pad->button_info[i];
    }
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int get_total_act_current(int skip_port, int skip_slot) {
    int total = 0;
    int port, slot, i;

    for (port = 0; port < padGetPortMax(); port++) {
        int *open_slot = &open_ports[port];
        for (slot = 0; slot < padGetSlotMax(port); slot++) {
            if (skip_port == port && skip_slot == slot) {
                continue;
            }
            if ((*open_slot >> slot) & 1) {
                pad_state_t *pad = &pad_states[port][slot];
                if (pad->mode_cur_id != 0) {
                    for (i = 0; i < pad->act_dir_size; i++) {
                        int actno = pad->act_align_data[i];
                        if (actno != 0xff && pad->act_dir_data[actno] != 0) {
                            total += pad->act_data[actno][3];
                        }
                    }
                }
            }
        }
    }
    return total;
}

static int check_act_current(int port, int slot, u_char *data) {
    int total;
    pad_state_t *pad;
    int i;

    total = get_total_act_current(port, slot);
    pad = &pad_states[port][slot];
    for (i = 0; i < 6; i++) {
        int actno = pad->act_align_data[i];
        if (actno != 0xff && data[actno] != 0) {
            if (total + pad->act_data[actno][3] > 60) {
                data[actno] = 0;
            } else {
                total += pad->act_data[actno][3];
            }
        }
    }
    return 1;
}

static void update_pad_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int port, slot;
    int err_cnt = 0;
    int i;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    port = pad->port;
    slot = pad->slot;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_UPDATE_PAD, WEF_CLEAR, NULL);

        sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(pad->mode_cur_id, pad->stat70bit, pad->model));
        sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(pad->mode_cur_id, pad->stat70bit));
        sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(pad->mode_cur_id));
        sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(pad->mode_cur_id));
        sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(pad->mode_cur_id));

        for (i = 0; i < 32; i++) {
            pad->in_buf[i] = 0;
            pad->out_buf[i] = 0;
        }

        sio2cmd_set_read_data(pad->mode_cur_id, pad->in_buf);
        for (i = 0; i < pad->act_dir_size; i++) {
            if (pad->act_align_data[i] != 0xff) {
                pad->in_buf[i + 3] = pad->act_dir_data[i];
            } else {
                pad->in_buf[i + 3] = 0xff;
            }
        }
        for (i = pad->act_dir_size; i < sio2cmd_get_tx_size(pad->mode_cur_id) - 3; i++) {
            pad->in_buf[i + 3] = 0;
        }

        sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
        SetEventFlag(pad->ef, EF_SIO2_READY);
        wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

        if (sio2tr_get_error(port, slot) == 0) {
            sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
            err_cnt = 0;
            if (pad->stat70bit == 1) {
                shift_rx_buf(pad->out_buf);
            }
            if (pad->out_buf[2] != 0x5a) {
                pad->button_data_ready = 0;
                pad->state = 5;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            } else if (pad->out_buf[1] != pad->mode_cur_id) {
                pad->button_data_ready = 0;
                pad->state = 5;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            } else {
                for (i = 0; i < 32; i++) {
                    pad->button_status[i] = pad->out_buf[i];
                }
                pad->button_data_ready = 1;
                if (pad->mode_config == 1) {
                    pad->state = 2;
                } else {
                    pad->state = 6;
                }
            }
        } else {
            pad->button_data_ready = 0;
            pad->state = 7;
            pad->find_pad_retries++;
            err_cnt += sio2tr_get_error(port, slot);
            if (err_cnt >= 10) {
                err_cnt = 0;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            }
        }

        SetEventFlag(pad->ef, EF_CMD_DONE);
    }
}

static void query_pad_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int id;
    int i, retry;
    u_char j;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;

    pad->mode_cur_id = 0;
    pad->mode_config = 1;
    pad->model = 0;
    pad->num_modes = 0;
    pad->num_actuators = 0;
    pad->num_act_combos = 0;

    for (i = 0; i < 4; i++) {
        pad->button_info[i] = 0;
        pad->button_mask[i] = 0;
    }

    pad->button_data_ready = 0;
    pad->act_dir_size = 0;
    pad->find_pad_retries = 0;
    pad->mode_cur_id = 0;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (find_pad_cmd(pad) == 1) {
            id = pad->mode_cur_id;
            pad->mode_cur_id = 0;
            pad->state = 5;
            break;
        }
        pad->state = 0;
    }

    retry = 0;
    while (retry < 10) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (enter_config_cmd(id, pad) == 1) {
            pad->mode_config = 2;
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = id;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (query_model_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    for (j = 0; j < pad->num_actuators; j++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_act_cmd(j, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    for (j = 0; j < pad->num_act_combos; j++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_comb_cmd(j, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    for (j = 0; j < pad->num_modes; j++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_mode_cmd(j, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    if (pad->mode_config == 2 && (pad->model & 2)) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_button_mask_cmd(pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (find_pad_cmd(pad) == 1) {
            id = pad->mode_cur_id;
            pad->state = 5;
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            pad->mode_cur_id = id;
            ExitThread();
            return;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }
}

static void set_main_mode_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_MAINMODE, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_MAINMODE, WEF_CLEAR, NULL);
        if (set_main_mode_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_MAINMODE, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->req_state = 0;
    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

static void set_act_align_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_ACTALIGN, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_ACTALIGN, WEF_CLEAR, NULL);
        if (set_act_align_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_ACTALIGN, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->req_state = 0;
    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

static void set_btn_info_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int i, retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
        if (set_button_info_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    for (i = 0; i < 12; i++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
            if (set_vref_param_cmd(i, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->req_state = 1;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->press_mode = 1;
    pad->current_task = TASK_UPDATE_PAD;
    pad->req_state = 0;
    ExitThread();
}

static void set_vref_param_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int i, retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_VREF, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    for (i = 0; i < 12; i++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_SET_VREF, WEF_CLEAR, NULL);
            if (set_vref_param_cmd(i, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->req_state = 1;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_VREF, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->req_state = 0;
    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

int start(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    if (RegisterLibraryEntries(&_exp_padman) != 0) {
        printf("padman: RegisterLibraryEntries Faild\n");
        return NO_RESIDENT_END;
    }

    if (pad_sif_init() == 0) {
        printf("padman: sif_init Faild\n");
        return NO_RESIDENT_END;
    }

    return RESIDENT_END;
}

int padInit(void) {
    struct EventFlagParam ef_param;
    struct ThreadParam th_param;
    int oldstat;
    pad_vblank_run_t *run = &vblank_ctx.run;

    run->ready = 0;
    run->busy = 0;
    vblank_ctx.end_flag = 0;

    sio2cmd_init();
    dev_find_init();
    dev_mouse_init();
    dev_negcon_init();
    dev_konamigun_init();
    dev_digital_init();
    dev_joystick_init();
    dev_guncon_init();
    dev_analog_init();
    dev_jogcon_init();
    dev_config_init();
    sio2tr_init();

    open_ports[0] = 0;
    open_ports[1] = 0;

    ef_param.attr = EA_MULTI;
    ef_param.initPattern = 0;
    vblank_ctx.ef = CreateEventFlag(&ef_param);
    if (vblank_ctx.ef == 0) {
        return 0;
    }

    th_param.attr = TH_C;
    th_param.entry = main_update_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x1000;
    run->update_thid = CreateThread(&th_param);
    if (run->update_thid == 0) {
        goto err;
    }
    StartThread(run->update_thid, NULL);

    th_param.attr = TH_C;
    th_param.entry = sio2_transfer_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    run->main_thid = CreateThread(&th_param);
    if (run->main_thid == 0) {
err:
        printf("CreateThread faild\n");
        return 0;
    }
    StartThread(run->main_thid, NULL);

    CpuSuspendIntr(&oldstat);
    RegisterVblankHandler(VB_START, 16, vblank_start, &vblank_ctx);
    CpuEnableIntr(oldstat);

    return 1;
}

int padEnd(void) {
    vblank_ctx.end_flag = 1;
    SetEventFlag(vblank_ctx.ef, EF_EXIT_THREAD);
    WaitEventFlag(vblank_ctx.ef, 8, WEF_OR | WEF_CLEAR, NULL);

    while (ReleaseVblankHandler(VB_START, vblank_start) != 0) {
        printf("Release Vblank Faild\n");
    }

    delete_main_threads(&vblank_ctx);
    return 1;
}

int padPortOpen(int port, int slot, int pad_area) {
    struct EventFlagParam ef_param;
    struct ThreadParam th_param;
    pad_state_t *pad;
    int *open_slot;

    if (port < 0 || port >= padGetPortMax()) {
        printf("padman invalid port number(%d)\n", port);
        return 0;
    }

    open_slot = &open_ports[port];
    pad = &pad_states[port][slot];
    if ((*open_slot >> slot) & 1) {
        printf("this slot is already open\n");
        return 0;
    }

    pad->port = (short)port;
    pad->slot = (short)slot;
    *open_slot |= (1 << slot);

    pad->state = 5;
    pad->req_state = 0;
    pad->frame = 0;
    pad->ee_addr = pad_area;
    pad->button_data_ready = 0;
    pad->act_dir_size = 0;
    pad->press_mode = 0;
    pad->current_task = TASK_NONE;
    pad->run_task = TASK_NONE;
    pad->unused_104 = 0;

    ef_param.attr = EA_MULTI;
    ef_param.initPattern = 0;
    pad->ef = CreateEventFlag(&ef_param);
    if (pad->ef == 0) {
        printf("Port Open faild\n");
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = update_pad_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    pad->update_thid = CreateThread(&th_param);
    if (pad->update_thid == 0) {
        printf("Port Open faild\n");
        return 0;
    }
    StartThread(pad->update_thid, NULL);

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = query_pad_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    pad->query_thid = CreateThread(&th_param);
    if (pad->query_thid == 0) {
        printf("Port Open faild\n");
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_main_mode_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    pad->set_main_mode_thid = CreateThread(&th_param);
    if (pad->set_main_mode_thid == 0) {
        printf("Port Open faild\n");
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_act_align_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    pad->set_act_align_thid = CreateThread(&th_param);
    if (pad->set_act_align_thid == 0) {
        printf("Port Open faild\n");
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_btn_info_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    pad->set_btn_info_thid = CreateThread(&th_param);
    if (pad->set_btn_info_thid == 0) {
        printf("Port Open faild\n");
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_vref_param_thread;
    th_param.initPriority = 32;
    th_param.stackSize = 0x400;
    pad->set_vref_param_thid = CreateThread(&th_param);
    if (pad->set_vref_param_thid == 0) {
        printf("Port Open faild\n");
        return 0;
    }

    if (pad->current_task >= 2) {
        printf("Port Open faild padman Busy\n");
        return 0;
    }

    sio2tr_enable(port, slot);
    pad->current_task = TASK_QUERY_PAD;
    StartThread(pad->query_thid, NULL);
    vblank_ctx.run.ready = 1;
    return 1;
}

int padPortClose(int port, int slot) {
    u_long respat;
    int *open_slot = &open_ports[port];
    pad_state_t *pad = &pad_states[port][slot];

    if (!((*open_slot >> slot) & 1)) {
        printf("PadPortClose: PORT-%d SLOT-%d is not open \n", port, slot);
        return 0;
    }
    if (pad->req_state == 2) {
        printf("PadPortClose: PORT-%d SLOT-%d Request faild\n", port, slot);
        return 0;
    }

    pad->run_task = TASK_CLOSE_PORT;
    pad->task_thid = 0;
    pad->req_state = 2;

    WaitEventFlag(pad->ef, EF_CLOSE_DONE, WEF_CLEAR, &respat);
    delete_pad_threads(pad);
    return 1;
}

int padGetInBuffer(int port, int slot, u_char *buf) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    for (i = 0; i < 32; i++) {
        buf[i] = pad->in_buf[i];
    }
    return 32;
}

int padReadData(int port, int slot, u_char *data) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->button_data_ready == 1) {
        data[0] = 0;
        data[1] = pad->mode_cur_id;
        data[31] = pad->button_status[2];
        for (i = 2; i < 31; i++) {
            data[i] = pad->button_status[i + 1];
        }

        if (pad->mode_cur_id == 0x12) {
            data[2] = 0xff;
            data[3] = 0xff;
            data[4] = 0;
            data[5] = 0;
        }

        return 32;
    } else {
        data[0] = 0xff;
        for (i = 1; i < 32; i++) {
            data[i] = 0;
        }
        return 0;
    }
}

int padGetModeConfig(int port, int slot) {
    pad_state_t *pad = &pad_states[port][slot];
    return pad->mode_config;
}

u_int padInfoAct(int port, int slot, int actno, int term) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (actno == -1) {
        return pad->num_actuators;
    }
    if (actno >= pad->num_actuators) {
        return -1;
    }
    if (term == 1) {
        return pad->act_data[actno][0];
    }
    if (term == 2) {
        return pad->act_data[actno][1];
    }
    if (term == 3) {
        return pad->act_data[actno][2];
    }
    if (term == 4) {
        return pad->act_data[actno][3];
    }
    return -1;
}

u_int padInfoComb(int port, int slot, int listno, int offs) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return -1;
    }
    if (listno == -1) {
        return pad->num_act_combos;
    }
    if (listno >= pad->num_act_combos) {
        return -1;
    }
    if (offs == -1) {
        return pad->comb_data[listno][0];
    }
    if (offs == 0) {
        return pad->comb_data[listno][1];
    }
    if (offs == 1) {
        return pad->comb_data[listno][2];
    }
    if (offs == 2) {
        return pad->comb_data[listno][3];
    }
    return -1;
}

u_int padInfoMode(int port, int slot, int term, int offs) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    switch (term) {
    case 1:
        if (pad->mode_cur_id == 0xf3) {
            return 0;
        }
        return pad->mode_cur_id >> 4;
    case 2:
        if (pad->mode_config == 1) {
            return 0;
        }
        return pad->mode_table[pad->mode_cur_offs];
    case 3:
        if (pad->mode_config == 1) {
            return 0;
        }
        return pad->mode_cur_offs;
    case 4:
        if (pad->mode_config == 1) {
            return 0;
        }
        if (offs == -1) {
            return pad->num_modes;
        }
        if (offs >= pad->num_modes) {
            return 0;
        }
        return pad->mode_table[offs];
    default:
        return -1;
    }
}

int padSetActDirect(int port, int slot, u_char *data) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (check_act_current(port, slot, data) == 0) {
        printf("Over Max Consumpt\n");
        return 0;
    }
    for (i = 0; i < 6; i++) {
        pad->act_dir_data[i] = data[i];
    }
    pad->act_dir_size = 6;
    return 1;
}

int padSetMainMode(int port, int slot, int offs, int lock) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (offs >= pad->num_modes) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    pad->mode_offs = (u_char)offs;
    pad->mode_lock = (u_char)lock;
    pad->run_task = TASK_SET_MAINMODE;
    pad->req_state = 2;
    pad->task_thid = pad->set_main_mode_thid;
    return 1;
}

int padSetActAlign(int port, int slot, u_char *data) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    for (i = 0; i < 6; i++) {
        pad->act_align_data[i] = data[i];
    }
    pad->req_state = 2;
    pad->run_task = TASK_SET_ACTALIGN;
    pad->task_thid = pad->set_act_align_thid;
    return 1;
}

int padSetVrefParam(int port, int slot, u_char *param) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2 || pad->model < 2 || pad->req_state == 2) {
        return 0;
    }

    for (i = 0; i < 12; i++) {
        pad->vref_param[i] = param[i];
    }
    pad->run_task = TASK_SET_VREF;
    pad->req_state = 2;
    pad->task_thid = pad->set_vref_param_thid;
    return 1;
}

int padSetButtonInfo(int port, int slot, u_int info) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (!(pad->model & 2)) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    info = (info << 6) | 0x3f;
    pad->button_info[0] = (u_char)(info & 0xff);
    pad->button_info[1] = (u_char)((info >> 8) & 0xff);
    pad->button_info[2] = (u_char)((info >> 16) & 0xff);
    pad->button_info[3] = (u_char)((info >> 24) & 0xff);

    for (i = 0; i < 12; i++) {
        pad->vref_param[i] = 2;
    }
    pad->run_task = TASK_SET_BTNINFO;
    pad->req_state = 2;
    pad->task_thid = pad->set_btn_info_thid;
    return 1;
}

int padInfoPressMode(int port, int slot) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2 || pad->model < 2) {
        return 0;
    }
    return pad->button_mask[0]
           + (pad->button_mask[1] << 8)
           + (pad->button_mask[2] << 16)
           + (pad->button_mask[3] << 24);
}

int padGetPortMax(void) {
    return 2;
}

int padGetSlotMax(int port) {
    return sio2_mtap_get_slot_max(port);
}
