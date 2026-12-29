#include "libsnd2_internal.h"

/* PS1 libsnd queried GetVideoMode() (0 = NTSC, 1 = PAL); on PS2 IOP this
 * helper returns MODE_NTSC (0) while keeping the retail branch schedule. */
static __inline__ int _SsGetVideoMode(void)
{
    return 0;
}

void SsSetTickMode(long tick_mode)
{
    int vmode = _SsGetVideoMode();

    if (tick_mode & SS_NOTICK) {
        _snd_seq_tick_env.manual_tick = 1;
        _snd_seq_tick_env.tick_mode = tick_mode & 0xfff;
    } else {
        _snd_seq_tick_env.manual_tick = 0;
        _snd_seq_tick_env.tick_mode = tick_mode;
    }

    if (_snd_seq_tick_env.tick_mode < SS_TICKMODE_MAX) {
        switch (_snd_seq_tick_env.tick_mode) {
        case SS_TICK50:
            VBLANK_MINUS = 50;
            if (vmode == 1) {
                _snd_seq_tick_env.tick_mode = SS_TICKVSYNC;
            } else {
                _snd_seq_tick_env.tick_mode = 50;
            }
            break;
        case SS_TICK60:
            VBLANK_MINUS = 60;
            if (vmode == 0) {
                _snd_seq_tick_env.tick_mode = SS_TICKVSYNC;
            } else {
                _snd_seq_tick_env.tick_mode = 60;
            }
            break;
        case SS_TICK120:
            VBLANK_MINUS = 120;
            break;
        case SS_TICK240:
            VBLANK_MINUS = 240;
            break;
        case SS_NOTICK0:
        case SS_TICKVSYNC:
            switch (vmode) {
            case 0:
                VBLANK_MINUS = 60;
                break;
            case 1:
                VBLANK_MINUS = 50;
                break;
            default:
                VBLANK_MINUS = 60;
                break;
            }
            break;
        default:
            VBLANK_MINUS = 60;
            break;
        }
    } else {
        VBLANK_MINUS = _snd_seq_tick_env.tick_mode;
    }
}
