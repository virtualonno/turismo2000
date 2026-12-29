#include "libsnd2_internal.h"

short SsUtGetProgAtr(short vabId, short progNum, ProgAtr *progatrptr)
{
    if (_svm_vab_used[vabId] == 1) {
        _SsVmVSetUp(vabId, progNum);
        progatrptr->tones = _svm_pg[progNum].tones;
        progatrptr->mvol = _svm_pg[progNum].mvol;
        progatrptr->prior = _svm_pg[progNum].prior;
        progatrptr->mode = _svm_pg[progNum].mode;
        progatrptr->mpan = _svm_pg[progNum].mpan;
        progatrptr->attr = _svm_pg[progNum].attr;
        return 0;
    } else {
        return -1;
    }
}
