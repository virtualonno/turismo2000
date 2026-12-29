#include "libsnd2_internal.h"

short SsUtSetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatrptr)
{
    short idx;

    if (_svm_vab_used[vabId] == 1) {
        _SsVmVSetUp(vabId, progNum);
        idx = (char)_svm_cur.field_07 * 16 + toneNum;
        _svm_tn[idx].prior = vagatrptr->prior;
        _svm_tn[idx].mode = vagatrptr->mode;
        _svm_tn[idx].vol = vagatrptr->vol;
        _svm_tn[idx].pan = vagatrptr->pan;
        _svm_tn[idx].center = vagatrptr->center;
        _svm_tn[idx].shift = vagatrptr->shift;
        _svm_tn[idx].max = vagatrptr->max;
        _svm_tn[idx].min = vagatrptr->min;
        _svm_tn[idx].vibW = vagatrptr->vibW;
        _svm_tn[idx].vibT = vagatrptr->vibT;
        _svm_tn[idx].porW = vagatrptr->porW;
        _svm_tn[idx].porT = vagatrptr->porT;
        _svm_tn[idx].pbmin = vagatrptr->pbmin;
        _svm_tn[idx].pbmax = vagatrptr->pbmax;
        _svm_tn[idx].adsr1 = vagatrptr->adsr1;
        _svm_tn[idx].adsr2 = vagatrptr->adsr2;
        _svm_tn[idx].prog = vagatrptr->prog;
        _svm_tn[idx].vag = vagatrptr->vag;
        return 0;
    } else {
        return -1;
    }
}
