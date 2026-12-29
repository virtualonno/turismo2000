#include "libsnd2_internal.h"

SeqTickEnv _snd_seq_tick_env = {
    60,
    1,
    SsSeqCalledTbyT,
    0,
    0,
    0,
    127,
    0
};

static void _SsTrapIntrVSync(void)
{
    if (_snd_seq_tick_env.vsync_callback != 0) {
        _snd_seq_tick_env.vsync_callback();
    }
    _snd_seq_tick_env.tick_callback();
}

static void _SsSeqCalledTbyT_1per2(void)
{
    static int n = 0;

    if (n == 0) {
        n = 1;
    } else {
        n = 0;
        _snd_seq_tick_env.tick_callback();
    }
}

static void _SsStart(int mode)
{
    int i;

    for (i = 0; i < 1000; i++) {
    }

    _snd_seq_tick_env.vsync_tick = 0;
    _snd_seq_tick_env.alarm_tick = 0;
    _snd_seq_tick_env.vsync_count = 6;
    _snd_seq_tick_env.vsync_callback = 0;

    switch (_snd_seq_tick_env.tick_mode) {
    case SS_NOTICK0:
        _snd_seq_tick_env.vsync_count = 127;
        return;
    case SS_TICK240:
        return;
    case SS_TICK120:
        break;
    case SS_TICKVSYNC:
        _snd_seq_tick_env.vsync_count = 0;
        if (mode == 0) {
            _snd_seq_tick_env.vsync_tick = 1;
        }
        return;
    default:
        if (_snd_seq_tick_env.manual_tick == 0) {
            if (_snd_seq_tick_env.tick_mode < 70) {
                SeqTickEnv *env = &_snd_seq_tick_env;
                env->alarm_tick++;
            }
        }
        break;
    }
}

void SsStart(void)
{
    _SsStart(1);
}

void SsStart2(void)
{
    _SsStart(0);
}
