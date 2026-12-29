#include "iop/kernel.h"
#include "libspu2_internal.h"

unsigned long _st_core = 0;
static long _spu_st_stat_int = 0;
static unsigned long _spu_st_start_voice_bit = 0;
static unsigned long _spu_st_start_tmp_voice_bit = 0;
static unsigned long _spu_st_start_add_voice_bit = 0;
static unsigned long _spu_st_start_prepare_voice_bit = 0;
static unsigned long _spu_st_start_prepare_tmp_voice_bit = 0;
static unsigned long _spu_st_start_prepared_voice_bit = 0;
static unsigned long _spu_st_stop_voice_bit = 0;
static unsigned long _spu_st_stop_saved_voice_bit = 0;
static unsigned long _spu_st_tmp_voice_bit = 0;

static unsigned long _spu_st_addrIRQ;
static SpuStCallbackProc volatile _spu_st_cb_transfer_finished;
static SpuStCallbackProc volatile _spu_st_cb_prepare_finished;
static SpuStCallbackProc volatile _spu_st_cb_stream_finished;
static SpuTransferCallbackProc _spu_st_cb_transfer_saved;
static SpuIRQCallbackProc _spu_st_cb_IRQ_saved;
static long _spu_st_start_voice_smallest;
static long _spu_st_start_tmp_voice_current;
static long _spu_st_start_prepare_voice_current;
static long _spu_st_start_prepare_voice_smallest;
static long _spu_st_stop_voice_smallest;
static SpuStEnv _spu_st_Info;
static long _spu_st_buf_sizeSBhalf;
static long _spu_st_bufferP;
static volatile long _spu_st_start_prepare_lock;
static volatile long _spu_st_start_add_lock;
static unsigned char _spu_st_save_final_block[24][16];

static void _SpuStSetMarkSTART(long voice)
{
    unsigned char *p = (unsigned char *)_spu_st_Info.voice[voice].data_addr;

    p++;
    *p = 6;
    *(p + 16) = 2;
    *(p + _spu_st_buf_sizeSBhalf - 16) = 2;
    FlushDcache();
}

static void _SpuStSetMarkEND(long voice)
{
    unsigned char *p = (unsigned char *)_spu_st_Info.voice[voice].data_addr;

    p++;
    *p = 2;
    *(p + 16) = 2;
    *(p + _spu_st_buf_sizeSBhalf - 16) = 3;
    FlushDcache();
}

static void _SpuStSetMarkFINAL(long voice)
{
    volatile unsigned char *dst = _spu_st_save_final_block[voice];
    long off = _spu_st_Info.voice[voice].last_size - 16;
    volatile unsigned char *src = (volatile unsigned char *)_spu_st_Info.voice[voice].data_addr + off;
    int i;

    *dst++ = *src;
    *src++ = 0;
    *dst++ = *src;
    *src++ = 7;
    for (i = 0; i < 14; i++) {
        *dst++ = *src;
        *src++ = 0;
    }
    FlushDcache();
}

static void _SpuStSetMarkFINALrecover(long voice)
{
    volatile unsigned char *src = _spu_st_save_final_block[voice];
    long off = _spu_st_Info.voice[voice].last_size - 16;
    volatile unsigned char *dst = (volatile unsigned char *)_spu_st_Info.voice[voice].data_addr + off;
    int i;

    for (i = 0; i < 16; i++) {
        *dst++ = *src++;
    }
    FlushDcache();
}

static SpuStVoiceAttr *_SpuStSetPrepareEnv(long voice)
{
    SpuStVoiceAttr *va = &_spu_st_Info.voice[voice];

    _spu_t(2, (va->buf_addr >> 4) << 3);
    _SpuStSetMarkSTART(voice);
    _spu_t(1);
    return va;
}

static void _SpuStCBPrepare(void)
{
    long v = _spu_st_start_prepare_voice_current;

    _spu_st_start_prepare_voice_bit &= ~(1 << v);
    if (_spu_st_start_prepare_voice_bit == 0) {
        SpuSetTransferCallback(_spu_st_cb_transfer_saved);
        if (_spu_st_Info.low_priority) {
            _spu_FsetPCR(1);
        }
        _spu_st_stat_int = 0x22;
        if (_spu_st_cb_prepare_finished) {
            _spu_st_cb_prepare_finished(_spu_st_start_prepare_tmp_voice_bit, SPU_ST_PREPARE);
            _spu_st_start_prepare_tmp_voice_bit = 0;
        }
    } else {
        SpuStVoiceAttr *va;

        for (v++; v < 24; v++) {
            if (_spu_st_start_prepare_voice_bit & (1 << v)) {
                break;
            }
        }
        _spu_st_start_prepare_voice_current = v;
        va = _SpuStSetPrepareEnv(v);
        _spu_t(3, va->data_addr, _spu_st_buf_sizeSBhalf);
    }
    FlushDcache();
}

static long _SpuStStartPrepare(unsigned long voice_bit)
{
    long i;
    SpuStVoiceAttr *va;

    for (i = 0; i < 24; i++) {
        if (voice_bit & (1 << i)) {
            break;
        }
    }

    switch (_spu_st_stat_int & 0xf0) {
    case 0x10:
        _spu_st_stat_int = 0x20;
        break;
    case 0x30:
        _spu_st_start_prepare_lock = 1;
        _spu_st_start_prepare_tmp_voice_bit = voice_bit;
        _spu_st_start_prepare_voice_bit = voice_bit;
        _spu_st_start_prepare_voice_current = i;
        _spu_st_start_prepare_lock = 0;
        goto done;
    case 0x20:
        return SPU_ST_WRONG_STATUS;
    default:
        return SPU_ST_WRONG_STATUS;
    }

    _spu_st_start_prepare_tmp_voice_bit = voice_bit;
    _spu_st_start_prepare_voice_bit = voice_bit;
    _spu_st_buf_sizeSBhalf = _spu_st_Info.size >> 1;
    _spu_st_cb_transfer_saved = SpuSetTransferCallback(_SpuStCBPrepare);
    if (_spu_st_Info.low_priority) {
        _spu_FsetPCR(0);
    }
    _spu_st_bufferP = 0;
    _spu_st_start_prepare_voice_current = i;
    va = _SpuStSetPrepareEnv(i);
    _spu_st_stat_int = 0x21;
    _spu_t(3, va->data_addr, _spu_st_buf_sizeSBhalf);
done:
    return SPU_ST_ACCEPT;
}

int IntFunc(void)
{
    Kprintf("*********------------\n");
    Kprintf("*********------------\n");
    Kprintf("*********------------\n");
    Kprintf("*********------------\n");
    Kprintf("*********------------\n");
    FlushDcache();
    return 1;
}

static SpuStVoiceAttr *_SpuStSetTransferEnv(long voice)
{
    SpuStVoiceAttr *va = &_spu_st_Info.voice[voice];
    long addr = (va->buf_addr >> 4) << 4;

    if (_spu_st_bufferP == 0) {
        _SpuStSetMarkSTART(voice);
    } else {
        addr += _spu_st_buf_sizeSBhalf;
        _SpuStSetMarkEND(voice);
    }

    _spu_t(2, addr >> 1);

    if (va->status == SPU_ST_STOP) {
        long i;

        _spu_st_start_voice_bit &= ~(1 << voice);
        _spu_st_stop_voice_bit |= (1 << voice);
        _SpuStSetMarkFINAL(voice);
        if (_spu_st_start_voice_bit != 0) {
            for (i = 0; i < 24; i++) {
                if (_spu_st_start_voice_bit & (1 << i)) {
                    break;
                }
            }
            _spu_st_start_voice_smallest = i;
        } else {
            _spu_st_start_voice_smallest = 24;
            for (i = 0; i < 24; i++) {
                if (_spu_st_stop_voice_bit & (1 << i)) {
                    break;
                }
            }
            _spu_st_stop_voice_smallest = i;
        }
    }

    _spu_t(1);
    return va;
}

long _SpuStCB_IRQfinal(void)
{
    unsigned long prev;

    prev = SpuSetCore(_st_core);
    SpuSetIRQ(SPU_OFF);
    SpuSetCore(prev);

    _spu_st_stat_int = 0x43;
    SpuSetIRQCallback(_spu_st_cb_IRQ_saved);
    SpuSetTransferCallback(_spu_st_cb_transfer_saved);
    if (_spu_st_Info.low_priority) {
        _spu_FsetPCR(1);
    }
    if (_spu_st_cb_stream_finished && _spu_st_stop_voice_bit) {
        _spu_st_cb_stream_finished(_spu_st_stop_voice_bit, SPU_ST_FINAL);
    }

    _spu_st_stop_voice_bit = 0;
    _spu_st_stop_saved_voice_bit = 0;
    _spu_st_stat_int = 0x10;
    return 1;
}

static long _SpuStCB_IRQ(void)
{
    long i;
    long max_size;
    long max_voice = -1;
    unsigned long prev;
    SpuStVoiceAttr *va;

    FlushDcache();

    prev = SpuSetCore(_st_core);
    SpuSetIRQ(SPU_OFF);
    SpuSetCore(prev);

    max_size = 0;
    if ((_spu_st_stat_int & 0xf0) == 0x40) {
        _spu_st_stat_int = 0x42;
    } else {
        _spu_st_stat_int = 0x33;
    }

    if (_spu_st_stop_voice_bit) {
        for (i = 0; i < 24; i++) {
            if (_spu_st_stop_voice_bit & (1 << i)) {
                unsigned long addr;
                long last_size;

                va = &_spu_st_Info.voice[i];
                addr = ((va->buf_addr >> 4) << 4) + va->last_size - 8;
                last_size = va->last_size;

                if (_spu_st_bufferP == 0) {
                    addr += _spu_st_buf_sizeSBhalf;
                }
                prev = SpuSetCore(_st_core);
                _spu_FsetRXX(i * 6 + 0xe2, (addr >> 4) << 4, 1);
                _spu_core = prev;
                if (max_size < last_size) {
                    max_size = last_size;
                    max_voice = i;
                }
            }
        }
    }

    if (_spu_st_start_voice_bit == 0) {
        if (max_size <= 8) {
            _SpuStCB_IRQfinal();
            return 1;
        }
        SpuSetIRQCallback((SpuIRQCallbackProc)_SpuStCB_IRQfinal);
        max_size -= 8;
        _spu_st_addrIRQ = ((_spu_st_Info.voice[max_voice].buf_addr >> 4) << 4) + max_size;
        if (_spu_st_bufferP == 0) {
            _spu_st_addrIRQ += _spu_st_buf_sizeSBhalf;
        }
        prev = SpuSetCore(_st_core);
        SpuSetIRQAddr(_spu_st_addrIRQ);
        SpuSetCore(prev);
    }

    if (_spu_st_cb_stream_finished && _spu_st_stop_saved_voice_bit) {
        _spu_st_cb_stream_finished(_spu_st_stop_saved_voice_bit, SPU_ST_PLAY);
    }

    if (_spu_st_start_voice_bit == 0) {
        _spu_st_stat_int = 0x41;
        prev = SpuSetCore(_st_core);
        SpuSetIRQ(SPU_ON);
        SpuSetCore(prev);
    } else {
        _spu_st_start_tmp_voice_bit = _spu_st_start_voice_bit;
        _spu_st_stop_saved_voice_bit = _spu_st_stop_voice_bit;
        _spu_st_start_tmp_voice_current = _spu_st_start_voice_smallest;

        if (_spu_st_bufferP == 0) {
            if (_spu_st_start_prepare_voice_bit && !_spu_st_start_prepare_lock) {
                _spu_st_start_tmp_voice_bit = _spu_st_start_voice_bit | _spu_st_start_prepare_voice_bit;
                _spu_st_start_prepared_voice_bit = _spu_st_start_prepare_voice_bit;
                _spu_st_start_prepare_tmp_voice_bit = _spu_st_start_prepare_voice_bit;
                _spu_st_start_prepare_voice_bit = 0;
                for (i = 0; i < 24; i++) {
                    if (_spu_st_start_tmp_voice_bit & (1 << i)) {
                        break;
                    }
                }
                _spu_st_start_tmp_voice_current = i;
            }
        } else {
            if (_spu_st_start_add_voice_bit && _spu_st_start_prepared_voice_bit && !_spu_st_start_add_lock) {
                unsigned long add_bit = _spu_st_start_add_voice_bit & _spu_st_start_prepared_voice_bit;

                prev = SpuSetCore(_st_core);
                SpuSetKey(SPU_ON, add_bit);
                SpuSetCore(prev);
                if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
                    prev = SpuSetCore(_st_core);
                    SpuFlush(SPU_EVENT_KEY);
                    SpuSetCore(prev);
                }
                _spu_st_start_prepared_voice_bit = 0;
                _spu_st_start_add_voice_bit = 0;
                _spu_st_start_voice_bit |= add_bit;
                _spu_st_start_tmp_voice_bit = _spu_st_start_voice_bit;
                for (i = 0; i < 24; i++) {
                    if (_spu_st_start_voice_bit & (1 << i)) {
                        break;
                    }
                }
                _spu_st_start_tmp_voice_current = i;
                _spu_st_start_voice_smallest = i;
            }
        }

        _spu_st_stop_voice_bit = 0;
        va = _SpuStSetTransferEnv(_spu_st_start_tmp_voice_current);
        _spu_st_stat_int = 0x31;
        _spu_t(3, va->data_addr, _spu_st_buf_sizeSBhalf);
    }

    FlushDcache();
    return 1;
}

static void _SpuStCB_Transfer(void)
{
    long v;
    SpuStVoiceAttr *va;
    unsigned long prev;

    FlushDcache();

    v = _spu_st_start_tmp_voice_current;
    _spu_st_start_tmp_voice_bit &= ~(1 << v);
    va = &_spu_st_Info.voice[v];
    if (va->status == SPU_ST_STOP) {
        _SpuStSetMarkFINALrecover(v);
        va->status = SPU_ST_PLAY;
    }

    prev = SpuSetCore(_st_core);
    _spu_FsetRXX(_spu_st_start_tmp_voice_current * 6 + 0xe2, (va->buf_addr >> 4) << 4, 1);
    SpuSetCore(prev);

    if (_spu_st_start_tmp_voice_bit == 0) {
        if (_spu_st_bufferP == 0) {
            if (_spu_st_cb_prepare_finished && _spu_st_start_prepare_tmp_voice_bit) {
                _spu_st_cb_prepare_finished(_spu_st_start_prepare_tmp_voice_bit, SPU_ST_PLAY);
                _spu_st_start_prepare_tmp_voice_bit = 0;
            }
        }
        if (_spu_st_cb_transfer_finished && _spu_st_start_voice_bit) {
            _spu_st_cb_transfer_finished(_spu_st_start_voice_bit, SPU_ST_PLAY);
        }

        v = _spu_st_stop_voice_smallest;
        if (_spu_st_start_voice_smallest < 24) {
            v = _spu_st_start_voice_smallest;
        }
        _spu_st_addrIRQ = (_spu_st_Info.voice[v].buf_addr >> 4) << 4;
        _spu_st_bufferP = (_spu_st_bufferP != 1);
        if (_spu_st_bufferP != 1) {
            _spu_st_addrIRQ += _spu_st_buf_sizeSBhalf;
        }

        prev = SpuSetCore(_st_core);
        SpuSetIRQAddr(_spu_st_addrIRQ);
        SpuSetCore(prev);

        prev = SpuSetCore(_st_core);
        SpuSetIRQ(SPU_ON);
        SpuSetCore(prev);

        _spu_st_stat_int = 0x40;
        if (_spu_st_start_voice_smallest < 24) {
            _spu_st_stat_int = 0x32;
        }
    } else {
        long i;

        for (i = _spu_st_start_tmp_voice_current + 1; i < 24; i++) {
            if (_spu_st_start_tmp_voice_bit & (1 << i)) {
                break;
            }
        }
        _spu_st_start_tmp_voice_current = i;
        va = _SpuStSetTransferEnv(i);
        _spu_t(3, va->data_addr, _spu_st_buf_sizeSBhalf);
    }

    FlushDcache();
}

static long _SpuStStart(unsigned long voice_bit)
{
    long i;
    unsigned long prev;
    unsigned long vb;
    SpuStVoiceAttr *va;

    FlushDcache();

    switch (_spu_st_stat_int & 0xf0) {
    case 0x10:
        return SPU_ST_WRONG_STATUS;
    case 0x20:
        if (_spu_st_stat_int != 0x22) {
            return SPU_ST_WRONG_STATUS;
        }
        _spu_st_stat_int = 0x30;
        vb = voice_bit;
        break;
    case 0x30:
        _spu_st_start_add_lock = 1;
        _spu_st_start_add_voice_bit = voice_bit;
        _spu_st_start_add_lock = 0;
        return SPU_ST_ACCEPT;
    default:
        return SPU_ST_WRONG_STATUS;
    }

    for (i = 0; i < 24; i++) {
        if (vb & (1 << i)) {
            break;
        }
    }

    prev = SpuSetCore(_st_core);
    SpuSetKey(SPU_ON, vb);
    SpuSetCore(prev);

    if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
        SpuFlush(SPU_EVENT_KEY);
    }

    _spu_st_start_voice_bit = voice_bit;
    _spu_st_start_tmp_voice_bit = voice_bit;
    _spu_st_stop_saved_voice_bit = 0;
    _spu_st_stop_voice_bit = 0;
    _spu_st_cb_transfer_saved = SpuSetTransferCallback(_SpuStCB_Transfer);
    if (_spu_st_Info.low_priority) {
        _spu_FsetPCR(0);
    }
    _spu_st_cb_IRQ_saved = SpuSetIRQCallback((SpuIRQCallbackProc)_SpuStCB_IRQ);
    _spu_st_bufferP = 1;
    _spu_st_start_tmp_voice_current = i;
    _spu_st_start_voice_smallest = i;
    va = _SpuStSetTransferEnv(i);

    prev = SpuSetCore(_st_core);
    SpuSetIRQ(SPU_OFF);
    SpuSetCore(prev);

    _spu_st_stat_int = 0x31;
    _spu_t(3, va->data_addr, _spu_st_buf_sizeSBhalf);
    FlushDcache();
    return SPU_ST_ACCEPT;
}

long SpuStTransfer(long flag, unsigned long voice_bit)
{
    if (_spu_st_stat_int == 0) {
        return SPU_ST_NOT_AVAILABLE;
    }

    voice_bit &= SPU_ALLCH;
    if (voice_bit == 0) {
        return SPU_ST_INVALID_ARGUMENT;
    }

    switch (flag) {
    case SPU_ST_PREPARE:
        return _SpuStStartPrepare(voice_bit);
    case SPU_ST_START:
    case SPU_ST_PLAY:
        return _SpuStStart(voice_bit);
    default:
        return SPU_ST_INVALID_ARGUMENT;
    }
}

static void _SpuStReset(void)
{
    int i;
    SpuStVoiceAttr *vp;

    _spu_st_cb_transfer_finished = NULL;
    _spu_st_cb_prepare_finished = NULL;
    _spu_st_cb_stream_finished = NULL;
    _spu_st_cb_transfer_saved = NULL;
    _spu_st_cb_IRQ_saved = NULL;
    _spu_st_start_voice_bit = 0;
    _spu_st_start_tmp_voice_bit = 0;
    _spu_st_start_add_voice_bit = 0;
    _spu_st_start_prepare_voice_bit = 0;
    _spu_st_start_prepare_tmp_voice_bit = 0;
    _spu_st_start_prepared_voice_bit = 0;
    _spu_st_stop_voice_bit = 0;
    _spu_st_stop_saved_voice_bit = 0;
    _spu_st_tmp_voice_bit = 0;
    _spu_st_start_voice_smallest = 24;
    _spu_st_start_tmp_voice_current = 24;
    _spu_st_start_prepare_voice_current = 24;
    _spu_st_start_prepare_voice_smallest = 24;
    _spu_st_stop_voice_smallest = 24;

    for (i = 0; i < 24; i++) {
        vp = &_spu_st_Info.voice[i];
        vp->status = SPU_ST_PLAY;
        vp->last_size = 0;
        vp->buf_addr = 0;
        vp->data_addr = 0;
    }

    _spu_st_Info.size = 0;
    _spu_st_Info.low_priority = 0;
    _spu_st_buf_sizeSBhalf = 0;
    _spu_st_bufferP = 0;
    _spu_st_start_prepare_lock = 0;
    _spu_st_start_add_lock = 0;
}

SpuStEnv *SpuStInit(long size)
{
    _spu_st_stat_int = 0x10;
    _SpuStReset();
    return &_spu_st_Info;
}

long SpuStQuit(void)
{
    if (_spu_st_stat_int != 0x10) {
        return SPU_ST_WRONG_STATUS;
    }
    _spu_st_stat_int = 0;
    _SpuStReset();
    return SPU_ST_ACCEPT;
}

long SpuStGetStatus(void)
{
    switch (_spu_st_stat_int & 0xf0) {
    case 0x00:
        return SPU_ST_NOT_AVAILABLE;
    case 0x10:
        return SPU_ST_IDLE;
    case 0x20:
        return SPU_ST_PREPARE;
    case 0x30:
        return SPU_ST_TRANSFER;
    case 0x40:
        return SPU_ST_FINAL;
    default:
        return SPU_ST_WRONG_STATUS;
    }
}

unsigned long SpuStGetVoiceStatus(void)
{
    return _spu_st_start_voice_bit;
}

SpuStCallbackProc SpuStSetPreparationFinishedCallback(SpuStCallbackProc func)
{
    SpuStCallbackProc prev = _spu_st_cb_prepare_finished;

    if (func != prev) {
        _spu_st_cb_prepare_finished = func;
    }
    return prev;
}

SpuStCallbackProc SpuStSetTransferFinishedCallback(SpuStCallbackProc func)
{
    SpuStCallbackProc prev = _spu_st_cb_transfer_finished;

    if (func != prev) {
        _spu_st_cb_transfer_finished = func;
    }
    return prev;
}

SpuStCallbackProc SpuStSetStreamFinishedCallback(SpuStCallbackProc func)
{
    SpuStCallbackProc prev = _spu_st_cb_stream_finished;

    if (func != prev) {
        _spu_st_cb_stream_finished = func;
    }
    return prev;
}

unsigned long SpuStSetCore(unsigned long core)
{
    unsigned long prev = _st_core;

    _st_core = core & 1;
    return prev;
}
