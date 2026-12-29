#define _SsInitSoundSep _SsInitSoundSep_header_decl
#include "libsnd2_internal.h"
#undef _SsInitSoundSep

extern int _SsInitSoundSep(short sep_no, short seq_num, short vab_id, unsigned char *addr);

short SsSepOpen(unsigned long *addr, short vab_id, short seq_num)
{
    int i;
    short j;
    short sep_no;
    int len;

    sep_no = 0;

    if (_snd_openflag == 0xffffffff) {
        printf("Can't Open Sequence data any more\n\n");
        return -1;
    }

    SsFCALL.noteon = (void (*)())_SsNoteOn;
    SsFCALL.programchange = (void (*)())_SsSetProgramChange;
    SsFCALL.metaevent = (void (*)())_SsGetMetaEvent;
    SsFCALL.pitchbend = (void (*)())_SsSetPitchBend;
    SsFCALL.control[CC_NUMBER] = (void (*)())_SsSetControlChange;
    SsFCALL.control[CC_BANKCHANGE] = (void (*)())_SsContBankChange;
    SsFCALL.control[CC_MAINVOL] = (void (*)())_SsContMainVol;
    SsFCALL.control[CC_PANPOT] = (void (*)())_SsContPanpot;
    SsFCALL.control[CC_EXPRESSION] = (void (*)())_SsContExpression;
    SsFCALL.control[CC_DAMPER] = (void (*)())_SsContDamper;
    SsFCALL.control[CC_NRPN1] = (void (*)())_SsContNrpn1;
    SsFCALL.control[CC_NRPN2] = (void (*)())_SsContNrpn2;
    SsFCALL.control[CC_RPN1] = (void (*)())_SsContRpn1;
    SsFCALL.control[CC_RPN2] = (void (*)())_SsContRpn2;
    SsFCALL.control[CC_EXTERNAL] = (void (*)())_SsContExternal;
    SsFCALL.control[CC_RESETALL] = (void (*)())_SsContResetAll;
    SsFCALL.control[CC_DATAENTRY] = (void (*)())_SsContDataEntry;
    SsFCALL.ccentry[DE_PRIORITY] = (void (*)())_SsSetNrpnVabAttr0;
    SsFCALL.ccentry[DE_MODE] = (void (*)())_SsSetNrpnVabAttr1;
    SsFCALL.ccentry[DE_LIMITL] = (void (*)())_SsSetNrpnVabAttr2;
    SsFCALL.ccentry[DE_LIMITH] = (void (*)())_SsSetNrpnVabAttr3;
    SsFCALL.ccentry[DE_ADSR_AR_L] = (void (*)())_SsSetNrpnVabAttr4;
    SsFCALL.ccentry[DE_ADSR_AR_E] = (void (*)())_SsSetNrpnVabAttr5;
    SsFCALL.ccentry[DE_ADSR_DR] = (void (*)())_SsSetNrpnVabAttr6;
    SsFCALL.ccentry[DE_ADSR_SL] = (void (*)())_SsSetNrpnVabAttr7;
    SsFCALL.ccentry[DE_ADSR_SR_L] = (void (*)())_SsSetNrpnVabAttr8;
    SsFCALL.ccentry[DE_ADSR_SR_E] = (void (*)())_SsSetNrpnVabAttr9;
    SsFCALL.ccentry[DE_ADSR_RR_L] = (void (*)())_SsSetNrpnVabAttr10;
    SsFCALL.ccentry[DE_ADSR_RR_E] = (void (*)())_SsSetNrpnVabAttr11;
    SsFCALL.ccentry[DE_ADSR_SR] = (void (*)())_SsSetNrpnVabAttr12;
    SsFCALL.ccentry[DE_VIB_TIME] = (void (*)())_SsSetNrpnVabAttr13;
    SsFCALL.ccentry[DE_PORTA_DEPTH] = (void (*)())_SsSetNrpnVabAttr14;
    SsFCALL.ccentry[DE_REV_TYPE] = (void (*)())_SsSetNrpnVabAttr15;
    SsFCALL.ccentry[DE_REV_DEPTH] = (void (*)())_SsSetNrpnVabAttr16;
    SsFCALL.ccentry[DE_ECHO_FB] = (void (*)())_SsSetNrpnVabAttr17;
    SsFCALL.ccentry[DE_ECHO_DELAY] = (void (*)())_SsSetNrpnVabAttr18;
    SsFCALL.ccentry[DE_DELAY] = (void (*)())_SsSetNrpnVabAttr19;

    for (i = 0; i < 32; i++) {
        if ((_snd_openflag & (1 << i)) == 0) {
            sep_no = i;
            break;
        }
    }

    _snd_openflag |= (1 << sep_no);

    for (j = 0; j < seq_num; j++) {
        len = _SsInitSoundSep(sep_no, j, vab_id, (unsigned char *)addr);
        if (len == -1) {
            return -1;
        }
        addr = (unsigned long *)((unsigned char *)addr + len);
    }

    return sep_no;
}
