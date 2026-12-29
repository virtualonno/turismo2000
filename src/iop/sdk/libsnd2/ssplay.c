#include "libsnd2_internal.h"

extern void Snd_SetPlayMode(short sep_no, short seq_no, char mode, short l_count);

void SsSeqPlay(short seq_access_num, char play_mode, short l_count)
{
    Snd_SetPlayMode(seq_access_num, 0, play_mode, l_count);
}

void SsSepPlay(short sep_access_num, short seq_num, char play_mode, short l_count)
{
    Snd_SetPlayMode(sep_access_num, seq_num, play_mode, l_count);
}
