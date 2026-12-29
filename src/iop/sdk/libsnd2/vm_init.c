#define _SsVmKeyOffNow _SsVmKeyOffNow_hdr
#include "libsnd2_internal.h"
#undef _SsVmKeyOffNow

extern void _spu_setInTransfer(long mode);
extern void _SsVmKeyOffNow(short mode);

unsigned short _svm_onos2;
unsigned short _svm_okon2;
long _autovol;
long _svm_envx_ptr;
unsigned short _svm_okof2;
unsigned short _svm_orev1;
unsigned short _svm_onos1;
unsigned short _svm_okon1;
unsigned short _svm_okof1;
long _autopan;
unsigned short _svm_orev2;

SndVoice _svm_voice[VOICE_MAX];
unsigned short _svm_envx_hist[32];
unsigned char _svm_sreg_dirty[VOICE_MAX];
SvmRegBuf _svm_sreg_buf;

VabHdr *_svm_vh;
short _svm_stereo_mono;
ProgAtr *_svm_pg;
short _svm_damper;
unsigned char _svm_auto_kof_mode;
short kMaxPrograms;
unsigned long *_svm_vg;
VagAtr *_svm_tn;
long _svm_vab_not_send_size;
char _SsVmMaxVoice;
short _svm_vab_count;

unsigned long _svm_vab_total[VAB_MAX];
SpuReverbAttr _svm_rattr;
unsigned long _svm_vab_start[VAB_MAX];
ProgAtr *_svm_vab_pg[VAB_MAX];
VabHdr *_svm_vab_vh[VAB_MAX];
VagAtr *_svm_vab_tn[VAB_MAX];
unsigned char _svm_vab_used[VAB_MAX];
SvmCur _svm_cur;
unsigned short gVabOffet[VAB_MAX];

static char _ss_spu_vm_rec[SPU_MALLOC_RECSIZ * (32 + 2)];

void _SsVmInit(char voice_count)
{
    SpuVoiceAttr s_attr;
    unsigned short i;
    short max_voice;

    _spu_setInTransfer(0);
    _svm_damper = 0;
    SpuInitMalloc(32, &_ss_spu_vm_rec[SPU_MALLOC_RECSIZ]);

    for (i = 0; i < 368; i++) {
        _svm_sreg_buf.raw[i] = 0;
    }
    for (i = 0; i < VOICE_MAX; i++) {
        _svm_sreg_dirty[i] = 0;
    }

    _svm_vab_count = 0;
    for (i = 0; i < VAB_MAX; i++) {
        _svm_vab_used[i] = 0;
    }

    max_voice = voice_count;
    if ((unsigned short)max_voice >= VOICE_MAX) {
        _SsVmMaxVoice = VOICE_MAX;
    } else {
        _SsVmMaxVoice = max_voice;
    }

    s_attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH |
                  SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
    s_attr.volume.left = 0;
    s_attr.volume.right = 0;
    s_attr.pitch = 0x1000;
    s_attr.addr = 0x5000;
    s_attr.adsr1 = 0x80ff;
    s_attr.adsr2 = 0x4000;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        _svm_voice[i].vabId = VOICE_MAX;
        _svm_voice[i].vagIdx = 255;
        _svm_voice[i].b_auto_vol = 0;
        _svm_voice[i].pitch = 0;
        _svm_voice[i].note = 0;
        _svm_voice[i].seq_sep_no = -1;
        _svm_voice[i].fake_program = 0;
        _svm_voice[i].prog = 0;
        _svm_voice[i].priority = 255;
        _svm_voice[i].tone = 0;
        _svm_voice[i].vol = 0;
        _svm_voice[i].pan = 64;
        _svm_voice[i].key_stat = 0;
        _svm_voice[i].auto_vol_dt1 = 0;
        _svm_voice[i].auto_vol_dt2 = 0;
        _svm_voice[i].auto_vol_cnt = 0;
        _svm_voice[i].auto_vol_step = 0;
        _svm_voice[i].auto_pan_dt1 = 0;
        _svm_voice[i].auto_pan_dt2 = 0;
        _svm_voice[i].auto_pan_cnt = 0;
        _svm_voice[i].auto_pan_step = 0;
        _svm_voice[i].voll = 0;
        _svm_voice[i].auto_pan_start = 0;

        s_attr.voice = 1 << i;
        SpuSetVoiceAttr(&s_attr);
        _svm_cur.field_18 = i;
        _SsVmKeyOffNow(1);
    }

    _svm_rattr.mask = 0;
    _svm_rattr.depth.left = 0x3fff;
    _svm_rattr.depth.right = 0x3fff;
    _svm_rattr.mode = 0;

    _svm_okon1 = 0;
    _svm_okon2 = 0;
    _svm_okof1 = 0;
    _svm_orev1 = 0;
    _svm_orev2 = 0;
    _svm_onos1 = 0;
    _svm_onos2 = 0;
    _svm_auto_kof_mode = 0;
    _svm_stereo_mono = 0;
    _svm_vab_not_send_size = 0;
    kMaxPrograms = 128;

    _SsVmFlush();
}
