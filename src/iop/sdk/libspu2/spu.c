#include <stdarg.h>
#include "iop/kernel.h"
#include "iop/loadcore.h"
#include "iop/stdio.h"
#include "iop/libspu2.h"

unsigned long _spu_core;
long SpuCommonError;
volatile unsigned short _spu_RQ[10];
short gDMADeliverEvent;
extern void SpuStopFreeRun(void);

volatile unsigned short *_spu_RXX = (volatile unsigned short *)0xbf900000;
static volatile unsigned long *_spu_madr = (volatile unsigned long *)0xbf8010c0;
static volatile unsigned long *_spu_bcr = (volatile unsigned long *)0xbf8010c4;
static volatile unsigned long *_spu_chcr = (volatile unsigned long *)0xbf8010c8;
static volatile unsigned long *_spu_sys_pcr = (volatile unsigned long *)0xbf8010f0;
static volatile unsigned long *_spu_delay = (volatile unsigned long *)0xbf801014;
unsigned long _spu_tsa[2] = { 0, 0 };
long _spu_transMode = 0;
long _spu_addrMode = 0;
long _spu_inTransfer = 1;
SpuTransferCallbackProc volatile _spu_transferCallback = NULL;
SpuTransferCallbackProc volatile _spu_AutoDMACallback = NULL;
SpuIRQCallbackProc volatile _spu_IRQCallback = NULL;
static unsigned char _spu_dummy[16] __attribute__((unused)) = {
    7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7,
};
static long _spu_dma_mode = 0;
static unsigned char *_spu_transfer_startaddr = NULL;
static unsigned long _spu_transfer_time = 0;

static volatile long gWhichBuff;
static unsigned char *volatile gHostAddr;
static volatile long gBufferSize48;
static volatile long gMode;

static void _spu_FwriteByIO(unsigned char *addr, unsigned long size);
static void _spu_FsetDelayW(long flag);
static void _spu_FsetDelayR(long flag);
void _spu_Fw1ts(void);

#define DMA_BLOCKS(x) (((x) / 64) + (((x) % 64) > 0))

long _spu_init(long hot)
{
    unsigned long i;
    long j;

    if (!hot) {
        *_spu_sys_pcr |= 0x000b0000;

        _spu_RXX[0x3b0 + _spu_core * 20] = 0;
        _spu_RXX[0x3b1 + _spu_core * 20] = 0;
        _spu_RXX[0x5b0 + _spu_core * 20] = 0;
        _spu_RXX[0x5b1 + _spu_core * 20] = 0;

        *(volatile unsigned short *)0xbf9007c0 = 0;
        _spu_Fw1ts();
        _spu_Fw1ts();
        *(volatile unsigned short *)0xbf9007c0 = 0x8000;
        _spu_Fw1ts();

        for (_spu_core = 0; _spu_core < 2; _spu_core++) {
            _spu_transMode = 0;
            _spu_tsa[_spu_core] = 0;
            ((volatile unsigned short *)0xbf9001b0)[_spu_core << 9] = 0;
            _spu_RXX[(_spu_core << 9) + 0xcd] = 0;
            _spu_Fw1ts();
            _spu_Fw1ts();
            _spu_RXX[(_spu_core << 9) + 0xcd] = 0x8000;
            _spu_RXX[0x3b0 + _spu_core * 20] = 0;
            _spu_RXX[0x3b1 + _spu_core * 20] = 0;

            i = 0;
            while (_spu_RXX[(_spu_core << 9) + 0x1a2] & 0x7ff) {
                if (++i > 3840) {
                    printf("SPU:T/O [%s]\n", "wait (reset)");
                    break;
                }
            }

            _spu_RXX[0x3b2 + _spu_core * 20] = 0;
            _spu_RXX[0x3b3 + _spu_core * 20] = 0;
            _spu_RXX[(_spu_core << 9) + 0xd2] = 0xffff;
            _spu_RXX[(_spu_core << 9) + 0xd3] = 0xffff;
            _spu_RXX[0xcd] &= ~0x80;

            for (j = 0; j < 10; j++) {
                _spu_RQ[j] = 0;
            }
        }
    }

    _spu_core = 0;

    if (!hot) {
        for (_spu_core = 0; _spu_core < 2; _spu_core++) {
            _spu_RXX[(_spu_core << 9) + 0xc0] = 0;
            _spu_RXX[(_spu_core << 9) + 0xc1] = 0;
            _spu_RXX[(_spu_core << 9) + 0xc2] = 0;
            _spu_RXX[(_spu_core << 9) + 0xc3] = 0;
            _spu_RXX[0x3c8 + _spu_core * 20] = 0;
            _spu_RXX[0x3c9 + _spu_core * 20] = 0;
            _spu_RXX[0x3ca + _spu_core * 20] = 0;
            _spu_RXX[0x3cb + _spu_core * 20] = 0;
        }
        _spu_core = 0;
    }

    SpuStopFreeRun();

    _spu_inTransfer = 1;
    _spu_transferCallback = NULL;
    _spu_IRQCallback = NULL;

    return 0;
}

static void _spu_FwriteByIO(unsigned char *addr, unsigned long size)
{
    long len;
    long i;
    unsigned long count;
    unsigned short tmp;
    unsigned short *p;

    _spu_RXX[0x2d5] = _spu_tsa[1] & 0xffff;
    _spu_RXX[0x2d4] = (long)_spu_tsa[1] >> 16;

    p = (unsigned short *)addr;
    while (size != 0) {
        len = (size > 64) ? 64 : size;
        for (i = 0; i < len; i += 2) {
            *(volatile unsigned short *)0xbf9001ac = *p++;
        }
        tmp = *(volatile unsigned short *)0xbf90019a;
        *(volatile unsigned short *)0xbf90019a = (tmp & ~0x30) | 0x10;

        count = 0;
        while (*(volatile unsigned short *)0xbf900344 & 0x400) {
            if (++count > 3840) {
                printf("SPU:T/O [%s]\n", "wait (SPU2_STATX_WRDY_M)");
                break;
            }
        }
        size -= len;
    }

    tmp = *(volatile unsigned short *)0xbf90019a;
    *(volatile unsigned short *)0xbf90019a = tmp & ~0x30;
}

int _spu_FiDMA(void)
{
    long count;
    unsigned long count2;

    count = 0;
    while ((*(volatile unsigned short *)0xbf900744 & 0x80) == 0) {
        if (++count > 0x01000000) {
            printf("SPU:T/O [%s]\n", "wait (SPU2_STATX_DREQ)");
            break;
        }
    }

    _spu_RXX[0x2cd] &= ~0x30;

    count2 = 0;
    while (_spu_RXX[0x2cd] & 0x30) {
        if (++count2 > 3840) {
            break;
        }
    }

    if (_spu_transferCallback) {
        _spu_transferCallback();
    } else {
        gDMADeliverEvent = 1;
    }

    FlushDcache();
    return 1;
}

int _spu_FiAutoDMA(void)
{
    if (gMode == 0) {
        *(volatile unsigned short *)0xbf90019a &= ~0x30;
        *(volatile unsigned short *)0xbf900198 &= ~0xc0;
        *(volatile unsigned short *)0xbf9001b0 = 0;
    } else {
        gWhichBuff = 1 - gWhichBuff;
        if (gWhichBuff == 0) {
            *(volatile unsigned long *)0xbf8010c0 = (unsigned long)gHostAddr;
        } else {
            *(volatile unsigned long *)0xbf8010c0 =
                (unsigned long)gHostAddr + (gBufferSize48 / 512) * 512;
        }
        if (gWhichBuff == 0) {
            *(volatile unsigned short *)0xbf8010c6 = DMA_BLOCKS((gBufferSize48 / 512) * 512);
        } else {
            *(volatile unsigned short *)0xbf8010c6 =
                DMA_BLOCKS(gBufferSize48 * 2 - (gBufferSize48 / 512) * 512);
        }
        *(volatile unsigned long *)0xbf8010c8 = 0x01000201;
    }

    if (_spu_AutoDMACallback) {
        _spu_AutoDMACallback();
    }

    FlushDcache();
    return 1;
}

void _spu_Fr_(unsigned char *addr, long spu_addr, unsigned long size)
{
    _spu_RXX[0x2d5] = spu_addr;
    _spu_RXX[0x2d4] = spu_addr >> 16;
    _spu_RXX[0x2cd] |= 0x30;
    _spu_FsetDelayR(1);
    *_spu_madr = (unsigned long)addr;
    *_spu_bcr = (size << 16) | 0x10;
    _spu_dma_mode = 1;
    *_spu_chcr = 0x01000200;
}

long _spu_t(long mode, ...)
{
    va_list ap;
    unsigned long arg;

    va_start(ap, mode);

    switch (mode) {
    case 2:
        arg = va_arg(ap, unsigned long);
        _spu_tsa[1] = arg;
        _spu_RXX[0x2d5] = _spu_tsa[1] & 0xffff;
        _spu_RXX[0x2d4] = (long)_spu_tsa[1] >> 16;
        break;
    case 1:
        _spu_RXX[0x2cd] = (_spu_RXX[0x2cd] & ~0x30) | 0x20;
        _spu_dma_mode = 0;
        break;
    case 0:
        _spu_RXX[0x2cd] |= 0x30;
        _spu_dma_mode = 1;
        break;
    case 3:
        if (_spu_dma_mode == 1) {
            _spu_FsetDelayR(1);
        } else {
            _spu_FsetDelayW(1);
        }
        arg = va_arg(ap, unsigned long);
        _spu_transfer_startaddr = (unsigned char *)arg;
        arg = va_arg(ap, unsigned long);
        _spu_transfer_time = (arg / 64) + ((arg % 64) > 0);
        _spu_madr[0x110] = (unsigned long)_spu_transfer_startaddr;
        _spu_bcr[0x110] = (_spu_transfer_time << 16) | 0x10;
        {
            unsigned long chcr;
            if (_spu_dma_mode == 1) {
                chcr = 0x01000200;
            } else {
                chcr = 0x01000201;
            }
            _spu_chcr[0x110] = chcr;
        }
        break;
    default:
        break;
    }

    va_end(ap);
    return 0;
}

long _spu_Fw(unsigned char *addr, unsigned long size)
{
    if (_spu_transMode == 0) {
        _spu_t(2, _spu_tsa[1]);
        _spu_t(1);
        _spu_t(3, addr, size);
    } else {
        _spu_FwriteByIO(addr, size);
    }
    return size;
}

long _spu_StopAutoDMA(void)
{
    *(volatile unsigned short *)0xbf90019a &= ~0x30;
    *(volatile unsigned short *)0xbf900198 &= ~0xf0;
    *(volatile unsigned short *)0xbf9001b0 = 0;
    *(volatile unsigned short *)0xbf90076c = *(volatile unsigned short *)0xbf90076e = 0;
    *(volatile unsigned short *)0xbf9001b0 = 0;
    return 0;
}

unsigned long _spu_AutoDMAGetStatus(void)
{
    unsigned long addr = 0;

    if (*(volatile unsigned short *)0xbf9001b0 != 0) {
        addr = *(volatile unsigned long *)0xbf8010c0;
    }
    return (gWhichBuff << 24) | (addr & 0x00ffffff);
}

long _spu_FwAutoDMA(unsigned char *addr, long size, long mode)
{
    gHostAddr = addr;
    gWhichBuff = 0;
    gBufferSize48 = size;
    gMode = mode;

    *(volatile unsigned short *)0xbf90019a &= ~0x30;
    *(volatile unsigned short *)0xbf9001a8 = 0;
    *(volatile unsigned short *)0xbf9001aa = 0;
    *(volatile unsigned short *)0xbf9001b0 = 1;
    *(volatile unsigned long *)0xbf8010c0 = (unsigned long)addr;
    *(volatile unsigned short *)0xbf8010c4 = 16;
    *(volatile unsigned short *)0xbf8010c6 = DMA_BLOCKS((gBufferSize48 / 512) * 512);
    *(volatile unsigned long *)0xbf8010c8 = 0x01000201;
    *(volatile unsigned short *)0xbf900198 |= 0xc0;
    *(volatile unsigned short *)0xbf90076c = *(volatile unsigned short *)0xbf90076e = 0x7fff;

    return size;
}

long _spu_Fr(unsigned char *addr, unsigned long size)
{
    _spu_t(2, _spu_tsa[1]);
    _spu_t(0);
    _spu_t(3, addr, size);
    return size;
}

void _spu_MGFsetRXX2(long offset, unsigned long val)
{
    val <<= 2;
    _spu_RXX[(_spu_core << 9) + offset] = val >> 16;
    _spu_RXX[(_spu_core << 9) + offset + 1] = val;
}

void _spu_FsetRXX(long offset, unsigned long val, long flag)
{
    if (flag == 0) {
        _spu_RXX[(_spu_core << 9) + offset] = (val << 2) >> 16;
        _spu_RXX[(_spu_core << 9) + offset + 1] = (val << 2);
    } else {
        _spu_RXX[(_spu_core << 9) + offset] = val >> 17;
        _spu_RXX[(_spu_core << 9) + offset + 1] = val >> 1;
    }
}

unsigned long _spu_FsetRXXa(long offset, unsigned long val)
{
    unsigned long ret = val >> 1;

    switch (offset) {
    case -1:
        return ret;
    case -2:
        return val;
    default:
        _spu_RXX[(_spu_core << 9) + offset] = ret;
        return val;
    }
}

unsigned long _spu_MGFgetRXX2(long offset)
{
    unsigned long hi = _spu_RXX[(_spu_core << 9) + offset];
    unsigned long lo = _spu_RXX[(_spu_core << 9) + offset + 1];

    return ((hi << 16) | lo) << 1;
}

void _spu_FsetPCR(long flag)
{
}

static void _spu_FsetDelayW(long flag)
{
    _spu_delay[flag << 8] = (_spu_delay[flag << 8] & 0xf0ffffff) | 0x20000000;
}

static void _spu_FsetDelayR(long flag)
{
    _spu_delay[flag << 8] = (_spu_delay[flag << 8] & 0xf0ffffff) | 0x22000000;
}

void _spu_Fw1ts(void)
{
    volatile long i;
    volatile long j;

    j = 13;
    for (i = 0; i < 60; i++) {
        j *= 13;
    }
}
