#include "iop/libspu2.h"

typedef struct {
    unsigned long queueing : 1;
} _SPU_ENV;

extern _SPU_ENV _spu_env;

void SpuSetEnv(SpuEnv *env)
{
    if (env->mask == 0 || (env->mask & SPU_ENV_EVENT_QUEUEING)) {
        if (env->queueing) {
            _spu_env.queueing = SPU_ON;
        } else {
            _spu_env.queueing = SPU_OFF;
        }
    }
}
