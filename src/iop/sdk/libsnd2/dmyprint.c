#include "libsnd2_internal.h"

void dmy_nothing1(short seq_access_num, short seq_num, unsigned char note, unsigned char voll)
{
}

void dmy_SsNoteOn(short seq_access_num, short seq_num, unsigned char note, unsigned char voll)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsNoteOn\n");
        is_first = 1;
    }
}

void dmy_SsSetProgramChange(short seq_access_num, short seq_num, unsigned char prog)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetProgramChange\n");
        is_first = 1;
    }
}

void dmy_SsGetMetaEvent(short seq_access_num, short seq_num, unsigned char ev)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsGetMetaEvent\n");
        is_first = 1;
    }
}

void dmy_SsSetPitchBend(short seq_access_num, short seq_num)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetPitchBend\n");
        is_first = 1;
    }
}

void dmy_SsSetControlChange(short seq_access_num, short seq_num, unsigned char c_data)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetControlChange\n");
        is_first = 1;
    }
}

void dmy_SsContBankChange(short seq_access_num, short seq_num)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContBankChange\n");
        is_first = 1;
    }
}

void dmy_SsContDataEntry(short seq_access_num, short seq_num, unsigned char c_data)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContDataEntry\n");
        is_first = 1;
    }
}

void dmy_SsContMainVol(short seq_access_num, short seq_num, unsigned char vol)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContMainVol\n");
        is_first = 1;
    }
}

void dmy_SsContPanpot(short seq_access_num, short seq_num, unsigned char panpot)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContPanpot\n");
        is_first = 1;
    }
}

void dmy_SsContExpression(short seq_access_num, short seq_num, unsigned char exp)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContExpression\n");
        is_first = 1;
    }
}

void dmy_SsContDamper(short seq_access_num, short seq_num, unsigned char damper)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContDamper\n");
        is_first = 1;
    }
}

void dmy_SsContExternal(short seq_access_num, short seq_num, unsigned char ext)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContExternal\n");
        is_first = 1;
    }
}

void dmy_SsContNrpn1(short seq_access_num, short seq_num, unsigned char nrpn)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContNrpn1\n");
        is_first = 1;
    }
}

void dmy_SsContNrpn2(short seq_access_num, short seq_num, unsigned char nrpn)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContNrpn2\n");
        is_first = 1;
    }
}

void dmy_SsContRpn1(short seq_access_num, short seq_num, unsigned char rpn)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContRpn1\n");
        is_first = 1;
    }
}

void dmy_SsContRpn2(short seq_access_num, short seq_num, unsigned char rpn)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContRpn2\n");
        is_first = 1;
    }
}

void dmy_SsContResetAll(short seq_access_num, short seq_num)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsContResetAll\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr0(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr0\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr1(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr1\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr2(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr2\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr3(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr3\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr4(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr4\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr5(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr5\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr6(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr6\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr7(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr7\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr8(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr8\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr9(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr9\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr10(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr10\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr11(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr11\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr12(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr12\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr13(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr13\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr14(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr14\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr15(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr15\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr16(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr16\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr17(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr17\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr18(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr18\n");
        is_first = 1;
    }
}

void dmy_SsSetNrpnVabAttr19(short vab_id, short prog, short tone, VagAtr vag_attr, short fn_idx, unsigned char val)
{
    static int is_first = 0;
    if (is_first == 0) {
        printf("_SsSetNrpnVabAttr19\n");
        is_first = 1;
    }
}
