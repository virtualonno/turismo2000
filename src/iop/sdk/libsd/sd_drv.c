#include <stdarg.h>
#include "iop/loadcore.h"
#include "iop/stdio.h"
#include "sd_internal.h"

#define SPU2_REG16(base, core) ((volatile u_short *)((base)) + ((core) << 9))
#define DMAC_REG32(base, ch)   ((volatile u_int *)((volatile u_short *)((base)) + ((ch) * 0x220)))
#define DMAC_REG16(base, ch)   ((volatile u_short *)((base)) + ((ch) * 0x220))

volatile u_short *g_sd_spu2_base = (volatile u_short *)0xbf900000;
volatile u_int *g_sd_dmac_madr = (volatile u_int *)0xbf8010c0;
volatile u_int *g_sd_dmac_bcr = (volatile u_int *)0xbf8010c4;
volatile u_int *g_sd_dmac_chcr = (volatile u_int *)0xbf8010c8;
volatile u_int *g_sd_dpcr = (volatile u_int *)0xbf8010f0;
volatile u_int *g_sd_spu_delay = (volatile u_int *)0xbf801014;
u_int g_sd_trans_addr[2] = { 0, 0 };
int g_sd_trans_mode[2] = { 0, 0 };
volatile int g_sd_trans_status[2] = { 1, 1 };
sceSdIRQCallback g_sd_irq_cb = NULL;
char g_sd_version[16] = "PsIIlibsd   14";

static int s_dma_dir = 0;
static u_int s_dma_addr = 0;
static u_int s_dma_blocks = 0;

static volatile int s_block_side[2];
static volatile u_int s_block_addr[2];
static volatile int s_block_size[2];

int _sd_reset(int flag)
{
    u_int count;
    int i;
    (void)flag;

    *(volatile u_short *)0xbf9007c0 = 0x0000;
    _sd_wait_loop();
    _sd_wait_loop();
    *(volatile u_short *)0xbf9007c0 = 0x8000;
    _sd_wait_loop();

    *g_sd_dpcr |= 0x000b0000;

    g_sd_spu2_base[g_sd_core * 20 + 0x3b0] = 0;
    g_sd_spu2_base[g_sd_core * 20 + 0x3b1] = 0;
    g_sd_spu2_base[g_sd_core * 20 + 0x5b0] = 0;
    g_sd_spu2_base[g_sd_core * 20 + 0x5b1] = 0;

    for (g_sd_core = 0; (u_int)g_sd_core < 2; g_sd_core++) {
        g_sd_trans_mode[g_sd_core] = 0;
        g_sd_trans_addr[g_sd_core] = 0;
        *((volatile u_short *)0xbf9001b0 + g_sd_core * 0x200) = 0;
        g_sd_spu2_base[g_sd_core * 0x200 + 0xcd] = 0;
        _sd_wait_loop();
        g_sd_spu2_base[g_sd_core * 0x200 + 0xcd] = 0x8000;
        g_sd_spu2_base[g_sd_core * 20 + 0x3b0] = 0;
        g_sd_spu2_base[g_sd_core * 20 + 0x3b1] = 0;

        count = 0;
        while ((g_sd_spu2_base[g_sd_core * 0x200 + 0x1a2] & 0x07ff) != 0) {
            if (++count > 0xf00) {
                printf("SPU:T/O [%s]\n", "wait (reset)");
                break;
            }
        }

        g_sd_spu2_base[g_sd_core * 0x200 + 0xd2] = 0xffff;
        g_sd_spu2_base[g_sd_core * 0x200 + 0xd3] = 0xffff;
    }

    for (i = 0; i < 2; i++) {
        g_sd_core = 1;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc0] = 0;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc1] = 0;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc2] = 0;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc3] = 0;
    }

    g_sd_core = 0;
    return 0;
}

void _sd_io_write(u_char *addr, u_int size, int ch)
{
    u_short *src = (u_short *)addr;
    int core_off;
    u_short attr;

    {
        volatile u_short *spu = (volatile u_short *)((ch << 10) + (u_int)g_sd_spu2_base);
        spu[0xd5] = (u_short)g_sd_trans_addr[ch];
        spu[0xd4] = (short)((int)g_sd_trans_addr[ch] >> 16);
    }

    core_off = ch << 9;
    while (size != 0) {
        int chunk = (size <= 0x40) ? (int)size : 0x40;
        int i;
        u_int count;

        for (i = 0; i < chunk; i += 2) {
            *((volatile u_short *)0xbf9001ac + core_off) = *src++;
        }

        attr = *((volatile u_short *)0xbf90019a + core_off);
        *((volatile u_short *)0xbf90019a + core_off) = (attr & 0xffcf) | 0x0010;

        count = 0;
        while ((*((volatile u_short *)0xbf900344 + core_off) & 0x0400) != 0) {
            if (++count > 0xf00) {
                printf("SPU:T/O [%s]\n", "wait (wrdy H -> L)");
                break;
            }
        }

        size -= chunk;
    }

    attr = *((volatile u_short *)0xbf90019a + core_off);
    *((volatile u_short *)0xbf90019a + core_off) = attr & 0xffcf;
}

int _sd_dma_intr_handler(void *arg)
{
    int mode = *(int *)arg;
    int ch = mode & 0xff;
    int dma_off;

    if ((mode & 0x0f00) == 0) {
        int count = 0;
        volatile u_short *statx = SPU2_REG16(0xbf900344, ch);

        while ((*statx & 0x0080) == 0) {
            if (++count > 0x01000000) {
                printf("SPU:T/O [%s]\n", "wait (SPU2_STATX_DREQ)");
                break;
            }
        }

        g_sd_spu2_base[(ch << 9) + 0xcd] &= 0xffcf;
        {
            u_int w = 0;
            while ((g_sd_spu2_base[(ch << 9) + 0xcd] & 0x0030) != 0) {
                if (++w > 0xf00)
                    break;
            }
        }

        if (g_sd_trans_cb[ch] != NULL) {
            g_sd_trans_cb[ch]();
        } else {
            g_sd_dma_finish[ch] = 1;
        }
    } else {
        dma_off = ch * 0x220;

        if ((mode & 0x1000) == 0) {
            *SPU2_REG16(0xbf90019a, ch) &= 0xffcf;
            *SPU2_REG16(0xbf900198, ch) &= 0xff3f;
            *SPU2_REG16(0xbf9001b0, ch) = 0;
        } else {
            s_block_side[ch] = 1 - s_block_side[ch];
            *((volatile u_int *)0xbf8010c0 + dma_off / 2) =
                s_block_addr[ch] + s_block_side[ch] * s_block_size[ch];
            *DMAC_REG16(0xbf8010c6, ch) =
                (s_block_size[ch] / 64) + ((s_block_size[ch] % 64) > 0);
            *((volatile u_int *)0xbf8010c8 + dma_off / 2) = 0x01000201;
        }

        if (g_sd_trans_cb[ch] != NULL) {
            g_sd_trans_cb[ch]();
        }
    }

    FlushDcache();
    return 1;
}

int _sd_dma_ctrl(int cmd, ...)
{
    va_list ap;
    u_short attr;
    u_int arg;

    va_start(ap, cmd);

    switch (cmd & 0xf) {
    case 2:
        arg = va_arg(ap, u_int);
        g_sd_trans_addr[cmd >> 4] = arg;
        g_sd_spu2_base[((cmd >> 4) << 9) + 0xd5] = (u_short)g_sd_trans_addr[cmd >> 4];
        g_sd_spu2_base[((cmd >> 4) << 9) + 0xd4] = (short)((int)g_sd_trans_addr[cmd >> 4] >> 16);
        break;

    case 1:
        attr = g_sd_spu2_base[((cmd >> 4) << 9) + 0xcd];
        s_dma_dir = 0;
        g_sd_spu2_base[((cmd >> 4) << 9) + 0xcd] = (attr & 0xffcf) | 0x0020;
        break;

    case 0:
        attr = g_sd_spu2_base[((cmd >> 4) << 9) + 0xcd];
        s_dma_dir = 1;
        g_sd_spu2_base[((cmd >> 4) << 9) + 0xcd] = attr | 0x0030;
        break;

    case 3:
        if (s_dma_dir == 1)
            _sd_dma_read_mode();
        else
            _sd_dma_write_mode();

        arg = va_arg(ap, u_int);
        s_dma_addr = arg;
        arg = va_arg(ap, u_int);
        {
            int dma_off;
            u_int chcr;
            s_dma_blocks = (arg >> 6) + ((arg & 0x3f) != 0);
            dma_off = (cmd >> 4) * 0x110;
            g_sd_dmac_madr[dma_off] = s_dma_addr;
            g_sd_dmac_bcr[dma_off] = (s_dma_blocks << 16) | 0x0010;
            chcr = (s_dma_dir == 1) ? 0x01000200 : 0x01000201;
            g_sd_dmac_chcr[dma_off] = chcr;
        }
        break;

    default:
        break;
    }

    va_end(ap);
    return 0;
}

int _sd_voice_write(int ch, u_char *addr, u_int size)
{
    if (g_sd_trans_mode[ch] == 0) {
        _sd_dma_ctrl((ch << 4) | 2, g_sd_trans_addr[ch]);
        _sd_dma_ctrl((ch << 4) | 1);
        _sd_dma_ctrl((ch << 4) | 3, addr, size);
    } else {
        _sd_io_write(addr, size, ch);
    }
    return size;
}

int _sd_block_stop(int ch)
{
    int dma_off = ch * 0x220;

    *((volatile u_int *)0xbf8010c8 + dma_off / 2) &= 0xfeffffff;
    *SPU2_REG16(0xbf90019a, ch) &= 0xffcf;
    *SPU2_REG16(0xbf9001b0, ch) = 0;
    return 0;
}

u_int _sd_block_stat(int ch)
{
    u_int madr;

    if (*SPU2_REG16(0xbf9001b0, ch) == 0) {
        madr = 0;
    } else {
        madr = *DMAC_REG32(0xbf8010c0, ch);
    }

    return (s_block_side[ch] << 24) | (madr & 0x00ffffff);
}

int _sd_block_write(u_char *addr, u_int size, int ch, u_short mode)
{
    u_short attr;
    int dma_off = ch * 0x220;
    (void)mode;

    s_block_addr[ch] = (u_int)addr;
    s_block_side[ch] = 0;
    s_block_size[ch] = size;

    attr = *SPU2_REG16(0xbf90019a, ch);
    *SPU2_REG16(0xbf90019a, ch) = attr & 0xffcf;
    *SPU2_REG16(0xbf9001a8, ch) = 0;
    *SPU2_REG16(0xbf9001aa, ch) = 0;
    *SPU2_REG16(0xbf9001b0, ch) = 1 << ch;

    *((volatile u_int *)0xbf8010c0 + dma_off / 2) = (u_int)addr;
    *DMAC_REG16(0xbf8010c4, ch) = 0x0010;
    *DMAC_REG16(0xbf8010c6, ch) =
        (s_block_size[ch] / 64) + ((s_block_size[ch] % 64) > 0);
    *((volatile u_int *)0xbf8010c8 + dma_off / 2) = 0x01000201;

    return size;
}

int _sd_block_read(u_char *addr, u_int size, int ch, u_short mode)
{
    u_short attr;
    int spu_off = ch << 9;
    int dma_off = ch * 0x220;
    int i;

    s_block_addr[ch] = (u_int)addr;
    s_block_side[ch] = 0;
    s_block_size[ch] = size;

    attr = *SPU2_REG16(0xbf90019a, ch);
    *SPU2_REG16(0xbf90019a, ch) = attr & 0xffcf;
    *SPU2_REG16(0xbf9001a8, ch) = 0;
    *SPU2_REG16(0xbf9001aa, ch) = ((mode & 0x0f00) << 1) + 0x0400;
    *SPU2_REG16(0xbf9001ae, ch) = (mode & 0xf000) >> 11;

    for (i = 0; i < 18744; i++)
        ;

    *((volatile u_short *)0xbf9001b0 + spu_off) = 4;

    *((volatile u_int *)0xbf8010c0 + dma_off / 2) = (u_int)addr;
    *((volatile u_short *)0xbf8010c4 + dma_off) = 0x0010;
    *((volatile u_short *)0xbf8010c6 + dma_off) =
        (s_block_size[ch] / 64) + ((s_block_size[ch] % 64) > 0);
    *((volatile u_int *)0xbf8010c8 + dma_off / 2) = 0x01000200;

    return size;
}

int _sd_voice_read(int ch, u_char *addr, u_int size)
{
    _sd_dma_ctrl((ch << 4) | 2, g_sd_trans_addr[ch]);
    _sd_dma_ctrl((ch << 4) | 0);
    _sd_dma_ctrl((ch << 4) | 3, addr, size);
    return size;
}

void _sd_set_rev_reg_addr(int reg, u_int val)
{
    u_int v = val << 2;
    volatile u_short *p = (volatile u_short *)((((g_sd_core << 9) + reg) << 1) + (u_int)g_sd_spu2_base);

    p[0] = v >> 16;
    p[1] = v;
}

void _sd_set_addr(int reg, u_int addr, int is_byte_addr)
{
    if (is_byte_addr == 0) {
        volatile u_short *p = (volatile u_short *)((((g_sd_core << 9) + reg) << 1) + (u_int)g_sd_spu2_base);
        u_int v = addr << 2;
        p[0] = v >> 16;
        p[1] = v;
    } else {
        volatile u_short *p = (volatile u_short *)((((g_sd_core << 9) + reg) << 1) + (u_int)g_sd_spu2_base);
        p[0] = addr >> 17;
        p[1] = addr >> 1;
    }
}

void _sd_dma_write_mode(void)
{
    volatile u_int *reg = (volatile u_int *)((u_int)g_sd_spu_delay + 0x400);
    *reg = (*reg & 0xf0ffffff) | 0x20000000;
}

void _sd_dma_read_mode(void)
{
    volatile u_int *reg = (volatile u_int *)((u_int)g_sd_spu_delay + 0x400);
    *reg = (*reg & 0xf0ffffff) | 0x22000000;
}

void _sd_wait_loop(void)
{
    volatile int i;
    volatile int v;

    v = 13;
    for (i = 0; i < 120; i++) {
        v *= 13;
    }
}
