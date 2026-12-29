#include "libsnd2_internal.h"

short SsUtGetVagAtr(short vabId, short progNum, short toneNum, VagAtr *vagatrptr)
{
    short idx;

    if (_svm_vab_used[vabId] == 1) {
        _SsVmVSetUp(vabId, progNum);
        idx = (char)_svm_cur.field_07 * 16 + toneNum;
        vagatrptr->prior = _svm_tn[idx].prior;
        vagatrptr->mode = _svm_tn[idx].mode;
        vagatrptr->vol = _svm_tn[idx].vol;
        vagatrptr->pan = _svm_tn[idx].pan;
        vagatrptr->center = _svm_tn[idx].center;
        vagatrptr->shift = _svm_tn[idx].shift;
        vagatrptr->max = _svm_tn[idx].max;
        vagatrptr->min = _svm_tn[idx].min;
        vagatrptr->vibW = _svm_tn[idx].vibW;
        vagatrptr->vibT = _svm_tn[idx].vibT;
        vagatrptr->porW = _svm_tn[idx].porW;
        vagatrptr->porT = _svm_tn[idx].porT;
        vagatrptr->pbmin = _svm_tn[idx].pbmin;
        vagatrptr->pbmax = _svm_tn[idx].pbmax;
        vagatrptr->adsr1 = _svm_tn[idx].adsr1;
        vagatrptr->adsr2 = _svm_tn[idx].adsr2;
        vagatrptr->prog = _svm_tn[idx].prog;
        vagatrptr->vag = _svm_tn[idx].vag;
        return 0;
    } else {
        return -1;
    }
}
