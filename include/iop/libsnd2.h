#ifndef IOP_LIBSND2_H
#define IOP_LIBSND2_H

#include "iop/types.h"

#define SSPLAY_INFINITY     0
#define SS_NOTICK           0x1000
#define SS_NOTICK0          0
#define SS_TICK60           1
#define SS_TICK240          2
#define SS_TICK120          3
#define SS_TICK50           4
#define SS_TICKVSYNC        5
#define SS_TICKMODE_MAX     6
#define SSPLAY_PAUSE        0
#define SSPLAY_PLAY         1
#define SS_SOFF             0
#define SS_SON              1
#define SS_MIX              0
#define SS_REV              1
#define SS_SERIAL_A         0
#define SS_SERIAL_B         1
#define SS_MUTE_OFF         0
#define SS_MUTE_ON          1
#define SS_IMEDIATE         0
#define SS_IMMEDIATE        0
#define SS_WAIT_COMPLETED   1

#define SS_REV_TYPE_OFF     0
#define SS_REV_TYPE_ROOM    1
#define SS_REV_TYPE_STUDIO_A 2
#define SS_REV_TYPE_STUDIO_B 3
#define SS_REV_TYPE_STUDIO_C 4
#define SS_REV_TYPE_HALL    5
#define SS_REV_TYPE_SPACE   6
#define SS_REV_TYPE_ECHO    7
#define SS_REV_TYPE_DELAY   8
#define SS_REV_TYPE_PIPE    9

#define SSSKIP_TICK         0
#define SSSKIP_NOTE4        1
#define SSSKIP_NOTE8        2
#define SSSKIP_BAR          3

#define SS_SEQ_TABSIZ       176

#define SND_VOLL            1
#define SND_VOLR            2
#define SND_ADSR1           4
#define SND_ADSR2           8
#define SND_ADDR            16
#define SND_PITCH           32

#define CC_NUMBER           0
#define CC_BANKCHANGE       1
#define CC_DATAENTRY        2
#define CC_MAINVOL          3
#define CC_PANPOT           4
#define CC_EXPRESSION       5
#define CC_DAMPER           6
#define CC_NRPN1            7
#define CC_NRPN2            8
#define CC_RPN1             9
#define CC_RPN2             10
#define CC_EXTERNAL         11
#define CC_RESETALL         12

#define DE_PRIORITY         0
#define DE_MODE             1
#define DE_LIMITL           2
#define DE_LIMITH           3
#define DE_ADSR_AR_L        4
#define DE_ADSR_AR_E        5
#define DE_ADSR_DR          6
#define DE_ADSR_SL          7
#define DE_ADSR_SR_L        8
#define DE_ADSR_SR_E        9
#define DE_ADSR_RR_L        10
#define DE_ADSR_RR_E        11
#define DE_ADSR_SR          12
#define DE_VIB_TIME         13
#define DE_PORTA_DEPTH      14
#define DE_REV_TYPE         15
#define DE_REV_DEPTH        16
#define DE_ECHO_FB          17
#define DE_ECHO_DELAY       18
#define DE_DELAY            19

typedef struct VabHdr {
    long form;
    long ver;
    long id;
    unsigned long fsize;
    unsigned short reserved0;
    unsigned short ps;
    unsigned short ts;
    unsigned short vs;
    unsigned char mvol;
    unsigned char pan;
    unsigned char attr1;
    unsigned char attr2;
    unsigned long reserved1;
} VabHdr;

typedef struct ProgAtr {
    unsigned char tones;
    unsigned char mvol;
    unsigned char prior;
    unsigned char mode;
    unsigned char mpan;
    char reserved0;
    short attr;
    unsigned long reserved1;
    unsigned long reserved2;
} ProgAtr;

typedef struct VagAtr {
    unsigned char prior;
    unsigned char mode;
    unsigned char vol;
    unsigned char pan;
    unsigned char center;
    unsigned char shift;
    unsigned char min;
    unsigned char max;
    unsigned char vibW;
    unsigned char vibT;
    unsigned char porW;
    unsigned char porT;
    unsigned char pbmin;
    unsigned char pbmax;
    unsigned char reserved1;
    unsigned char reserved2;
    unsigned short adsr1;
    unsigned short adsr2;
    short prog;
    short vag;
    short reserved[4];
} VagAtr;

typedef struct {
    unsigned short left;
    unsigned short right;
} SndVolume;

typedef struct SndVolume2 {
    short left;
    short right;
} SndVolume2;

typedef struct SndRegisterAttr {
    SndVolume2 volume;
    short pitch;
    short mask;
    short addr;
    short adsr1;
    short adsr2;
} SndRegisterAttr;

typedef struct SndVoiceStats {
    short vagId;
    short vabId;
    unsigned short pitch;
    short note;
    short tone;
    short prog_num;
    short prog_actual;
    short vol;
    short pan;
} SndVoiceStats;

typedef void (*SsMarkCallbackProc)(short, short, short);

typedef struct {
    void (*noteon)();
    void (*programchange)();
    void (*pitchbend)();
    void (*metaevent)();
    void (*control[13])();
    void (*ccentry[20])();
} _SsFCALL;

extern _SsFCALL SsFCALL;

extern short SsVabOpenHead(unsigned char *addr, short vabid);
extern short SsVabOpenHeadSticky(unsigned char *addr, short vabid, unsigned long sbaddr);
extern short SsVabTransBody(unsigned char *addr, short vabid);
extern short SsVabTransBodyPartly(unsigned char *addr, unsigned long bufsize, short vabid);
extern short SsVabTransCompleted(short immediateFlag);
extern void SsVabClose(short vabid);
extern void SsPitchCorrect(short pitchCorrect);
extern void SsInit(void);
extern void SsSetTableSize(char *table, short s_max, short t_max);
extern void SsSetTickMode(long tick_mode);
extern void SsStart(void);
extern void SsStart2(void);
extern void SsEnd(void);
extern void SsQuit(void);
extern void SsSeqCalledTbyT(void);
extern short SsSeqOpen(unsigned long *addr, short vab_id);
extern void SsSeqPlay(short seq_access_num, char play_mode, short l_count);
extern void SsSeqPlayPtoP(short seq_access_num, short seq_num, unsigned char *start_point,
                          unsigned char *end_point, char play_mode, short l_count);
extern void SsSeqPause(short seq_access_num);
extern void SsSeqReplay(short seq_access_num);
extern int SsSeqSkip(short seq_access_num, short seq_num, char unit, short count);
extern void SsSeqStop(short seq_access_num);
extern void SsSeqSetVol(short seq_access_num, short voll, short volr);
extern void SsSeqSetNext(short seq_access_num1, short seq_access_num2);
extern void SsSeqSetCrescendo(short seq_access_num, short vol, long v_time);
extern void SsSeqSetDecrescendo(short seq_access_num, short vol, long v_time);
extern void SsSeqSetAccelerando(short seq_access_num, long tempo, long v_time);
extern void SsSeqSetRitardando(short seq_access_num, long tempo, long v_time);
extern void SsSeqClose(short seq_access_num);
extern short SsSepOpen(unsigned long *addr, short vab_id, short seq_num);
extern void SsSepPlay(short sep_access_num, short seq_num, char play_mode, short l_count);
extern void SsSepPause(short sep_access_num, short seq_num);
extern void SsSepReplay(short sep_access_num, short seq_num);
extern void SsSepStop(short sep_access_num, short seq_num);
extern void SsSepSetVol(short sep_access_num, short seq_num, short voll, short volr);
extern void SsSepSetCrescendo(short sep_access_num, short seq_num, short vol, long v_time);
extern void SsSepSetDecrescendo(short sep_access_num, short seq_num, short vol, long v_time);
extern void SsSepSetAccelerando(short sep_access_num, short seq_num, long tempo, long v_time);
extern void SsSepSetRitardando(short sep_access_num, short seq_num, long tempo, long v_time);
extern void SsSepClose(short sep_access_num);
extern long SsVoKeyOn(long vab_pro, long pitch, unsigned short volL, unsigned short volR);
extern long SsVoKeyOff(long vab_pro, long pitch);
extern void SsSetMVol(short voll, short volr);
extern void SsSetMono(void);
extern void SsSetStereo(void);
extern void SsSetTempo(short seq_access_num, short seq_num, short tempo);
extern void SsSetLoop(short access_num, short seq_num, short l_count);
extern short SsIsEos(short access_num, short seq_num);
extern void SsPlayBack(short access_num, short seq_num, short l_count);
extern char SsSetReservedVoice(char voices);
extern short SsUtGetProgAtr(short vabId, short progNum, ProgAtr *progatrptr);
extern short SsUtGetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatrptr);
extern short SsUtSetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatrptr);
extern void SsUtReverbOn(void);
extern void SsUtReverbOff(void);
extern short SsUtSetReverbType(short type);
extern void SsUtSetReverbDepth(short ldepth, short rdepth);
extern void SsUtSetReverbFeedback(short feedback);
extern void SsUtSetReverbDelay(short delay);
extern void SsSetAutoKeyOffMode(short mode);
extern void SsUtFlush(void);
extern unsigned long SsUtGetVBaddrInSB(short vabId);
extern long SsUtGetVagAddr(short vabId, short vagId);
extern unsigned long SsUtGetVagAddrFromTone(short vabId, short progId, short toneId);
extern void SsSetNext(short access_num1, short seq_num1, short access_num2, short seq_num2);
extern void SsSeqGetVol(short access_num, short seq_num, short *voll, short *volr);
extern void SsChannelMute(short sep_access_num, short seq_num, long channels);
extern unsigned char *SsGetCurrentPoint(short sep_access_num, short seq_num);
extern int SsSetCurrentPoint(short sep_access_num, short seq_num, unsigned char *point);
extern long SsGetChannelMute(short sep_access_num, short seq_num);
extern void SsSetVoiceMask(unsigned long s_voice);
extern unsigned long SsGetVoiceMask(void);
extern void SsQueueRegisters(long voice, SndRegisterAttr *sra);
extern void SsQueueKeyOn(long voices);
extern void SsQueueReverb(long voices, long reverb);
extern short SsGetActualProgFromProg(short vabId, short prog);
extern unsigned short SsPitchFromNote(short note, short fine, unsigned char centre, unsigned char shift);
extern short SsVoiceCheck(long voice, long vabId, short note);
extern char SsBlockVoiceAllocation(void);
extern char SsUnBlockVoiceAllocation(void);
extern long SsAllocateVoices(unsigned char voices, unsigned char priority);

extern void _SsNoteOn(short, short, unsigned char, unsigned char);
extern void _SsSetProgramChange(short, short, unsigned char);
extern void _SsGetMetaEvent(short, short, unsigned char);
extern void _SsSetPitchBend(short, short);
extern void _SsSetControlChange(short, short, unsigned char);
extern void _SsContBankChange(short, short);
extern void _SsContDataEntry(short, short, unsigned char);
extern void _SsContMainVol(short, short, unsigned char);
extern void _SsContPanpot(short, short, unsigned char);
extern void _SsContExpression(short, short, unsigned char);
extern void _SsContDamper(short, short, unsigned char);
extern void _SsContExternal(short, short, unsigned char);
extern void _SsContNrpn1(short, short, unsigned char);
extern void _SsContNrpn2(short, short, unsigned char);
extern void _SsContRpn1(short, short, unsigned char);
extern void _SsContRpn2(short, short, unsigned char);
extern void _SsContResetAll(short, short);

extern void _SsSetNrpnVabAttr0(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr1(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr2(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr3(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr4(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr5(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr6(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr7(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr8(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr9(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr10(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr11(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr12(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr13(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr14(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr15(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr16(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr17(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr18(short, short, short, VagAtr, short, unsigned char);
extern void _SsSetNrpnVabAttr19(short, short, short, VagAtr, short, unsigned char);

extern void dmy_nothing1(short, short, unsigned char, unsigned char);
extern void dmy_SsNoteOn(short, short, unsigned char, unsigned char);
extern void dmy_SsSetProgramChange(short, short, unsigned char);
extern void dmy_SsGetMetaEvent(short, short, unsigned char);
extern void dmy_SsSetPitchBend(short, short);
extern void dmy_SsSetControlChange(short, short, unsigned char);
extern void dmy_SsContBankChange(short, short);
extern void dmy_SsContDataEntry(short, short, unsigned char);
extern void dmy_SsContMainVol(short, short, unsigned char);
extern void dmy_SsContPanpot(short, short, unsigned char);
extern void dmy_SsContExpression(short, short, unsigned char);
extern void dmy_SsContDamper(short, short, unsigned char);
extern void dmy_SsContExternal(short, short, unsigned char);
extern void dmy_SsContNrpn1(short, short, unsigned char);
extern void dmy_SsContNrpn2(short, short, unsigned char);
extern void dmy_SsContRpn1(short, short, unsigned char);
extern void dmy_SsContRpn2(short, short, unsigned char);
extern void dmy_SsContResetAll(short, short);
extern void dmy_SsSetNrpnVabAttr0(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr1(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr2(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr3(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr4(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr5(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr6(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr7(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr8(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr9(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr10(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr11(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr12(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr13(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr14(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr15(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr16(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr17(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr18(short, short, short, VagAtr, short, unsigned char);
extern void dmy_SsSetNrpnVabAttr19(short, short, short, VagAtr, short, unsigned char);

#endif /* IOP_LIBSND2_H */
