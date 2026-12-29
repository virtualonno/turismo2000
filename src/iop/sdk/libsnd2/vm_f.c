#define _svm_envx_hist _svm_envx_hist_hdr
#define _svm_auto_kof_mode _svm_auto_kof_mode_hdr
#define _autovol _autovol_hdr
#define _autopan _autopan_hdr
#include "libsnd2_internal.h"
#undef _svm_envx_hist
#undef _svm_auto_kof_mode
#undef _autovol
#undef _autopan

#include "iop/stdio.h"

extern unsigned long _svm_envx_hist[16];
extern char _svm_auto_kof_mode;
extern void (*_autovol)(int);
extern void (*_autopan)(int);

extern void SpuGetVoiceEnvelope(int vNum, short *envx);

void wait1fsa(void)
{
    volatile int i;
    volatile int x;

    x = 13;
    for (i = 0; i < 1000; i++) {
        x *= 3;
    }
}

void DumpSpu(void)
{
    unsigned short i;
    unsigned short val;

    for (i = 0; i < 418; i++) {
        unsigned long core = SpuGetCore();
        unsigned long off = i * 2;
        val = *(volatile unsigned short *)(0xbf900000 + (off + (core << 10)));
        printf("  0x%3x  0x%4x \n", i, val);
    }
    for (i = 944; i < 964; i++) {
        unsigned long core = SpuGetCore();
        unsigned long off = i * 2;
        unsigned long c = core * 40;
        val = *(volatile unsigned short *)(0xbf900000 + (off + c));
        printf("  0x%3x  0x%4x \n", i, val);
    }
    printf(" ------------------------------------\n");
}

void DumpVoice(void)
{
    unsigned short i;
    unsigned short j;
    unsigned short val;

    for (i = 0; i < 16; i++) {
        if ((*(volatile unsigned short *)0xbf9001a0 >> i) & 1) {
            unsigned long base1;
            unsigned long base2;

            printf("voice = %d\n", i);
            j = 0;
            base1 = i * 16;
            for (; j < 8; j++) {
                val = *(volatile unsigned short *)(0xbf900000 + ((j * 2) + base1));
                printf("  0x%3x  0x%4x \n", j, val);
            }
            j = 224;
            base2 = i * 12;
            for (; j < 230; j++) {
                val = *(volatile unsigned short *)(0xbf900000 + ((j * 2) + base2));
                printf("  0x%3x  0x%4x \n", j, val);
            }
            printf(" ------------------------------------\n");
        }
    }
}

void DumpVoice2(void)
{
    unsigned short i;
    unsigned short j;
    unsigned short val;

    for (i = 0; i < 16; i++) {
        if ((_svm_okon1 >> i) & 1) {
            unsigned long base1;
            unsigned long base2;

            if (i >= 5) {
                ((volatile unsigned short *)0xbf900000)[i * 8] = 0;
                ((volatile unsigned short *)0xbf900002)[i * 8] = 0;
            }
            printf("voice = %d\n", i);
            j = 0;
            base1 = i * 16;
            for (; j < 8; j++) {
                val = *(volatile unsigned short *)(0xbf900000 + ((j * 2) + base1));
                printf("  0x%3x  0x%4x \n", j, val);
            }
            j = 224;
            base2 = i * 12;
            for (; j < 230; j++) {
                val = *(volatile unsigned short *)(0xbf900000 + ((j * 2) + base2));
                printf("  0x%3x  0x%4x \n", j, val);
            }
            printf(" ------------------------------------\n");
        }
    }
}

void _SsVmFlush(void)
{
    SpuVoiceAttr s_attr;
    int i;
    long mask;
    unsigned long hist;
    unsigned long tmp;
    short key1;
    unsigned char key2;

    _svm_envx_ptr = (_svm_envx_ptr + 1) & 0xf;
    _svm_envx_hist[_svm_envx_ptr] = 0;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        SpuGetVoiceEnvelope(i, &_svm_voice[i].note);
        if ((unsigned short)_svm_voice[i].note == 0) {
            _svm_envx_hist[_svm_envx_ptr] |= (1 << i);
        }
    }

    if (_svm_auto_kof_mode == 0) {
        hist = 0xffffffff;
        for (i = 0; i < 15; i++) {
            hist &= _svm_envx_hist[i];
        }
        for (i = 0; i < _SsVmMaxVoice; i++) {
            if (hist & (1 << i)) {
                if ((char)_svm_voice[i].b_auto_vol == 2) {
                    if (i < 16) {
                        key1 = 1 << i;
                        key2 = 0;
                    } else {
                        key1 = 0;
                        key2 = 1 << (i - 16);
                    }
                    SpuSetNoiseVoice(SPU_OFF, (key2 << 16) | key1);
                }
                _svm_voice[i].b_auto_vol = 0;
            }
        }
    }

    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;

    for (i = 0; i < VOICE_MAX; i++) {
        if (_svm_voice[i].auto_vol_dt1 != 0) {
            _autovol(i);
        }
        if (_svm_voice[i].auto_pan_dt1 != 0) {
            _autopan(i);
        }
    }

    for (i = 0; i < VOICE_MAX; i++) {
        s_attr.mask = 0;
        s_attr.voice = 1 << i;

        if (_svm_sreg_dirty[i] & 0x01) {
            s_attr.mask |= SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            s_attr.volume.left = _svm_sreg_buf.raw[i * 8 + 0];
            s_attr.volume.right = _svm_sreg_buf.raw[i * 8 + 1];
            if (s_attr.volume.left == 614) {
                s_attr.volume.left = 615;
            }
            if (s_attr.volume.right == 614) {
                s_attr.volume.right = 615;
            }
        }
        if (_svm_sreg_dirty[i] & 0x04) {
            s_attr.mask |= SPU_VOICE_PITCH;
            s_attr.pitch = _svm_sreg_buf.raw[i * 8 + 2];
        }
        if (_svm_sreg_dirty[i] & 0x08) {
            s_attr.mask |= SPU_VOICE_WDSA;
            s_attr.addr = (_svm_sreg_buf.raw[i * 8 + 224] << 4) +
                          (_svm_sreg_buf.raw[i * 8 + 226] << 20);
        }
        if (_svm_sreg_dirty[i] & 0x10) {
            s_attr.mask |= SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
            s_attr.adsr1 = _svm_sreg_buf.raw[i * 8 + 3];
            s_attr.adsr2 = _svm_sreg_buf.raw[i * 8 + 4];
        }
        if (s_attr.mask != 0) {
            SpuSetVoiceAttr(&s_attr);
        }
        _svm_sreg_dirty[i] = 0;
    }

    SpuSetKey(SPU_OFF, (((unsigned char)_svm_okof2) << 16) | _svm_okof1);
    SpuSetKey(SPU_ON, (((unsigned char)_svm_okon2) << 16) | _svm_okon1);

    mask = (long)0x00ffffff >> (VOICE_MAX - _SsVmMaxVoice);
    tmp = ((_svm_orev2 << 16) | _svm_orev1) & mask;
    SpuSetReverbVoice(SPU_BIT, tmp | (SpuGetReverbVoice() & ~mask));
    tmp = ((_svm_onos2 << 16) | _svm_onos1) & mask;
    SpuSetNoiseVoice(SPU_BIT, tmp | (SpuGetNoiseVoice() & ~mask));

    _svm_okof1 = 0;
    _svm_okof2 = 0;
    _svm_okon1 = 0;
    _svm_okon2 = 0;
    _svm_onos1 = 0;
    _svm_onos2 = 0;
}
