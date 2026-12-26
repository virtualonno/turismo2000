#include "movie_player.h"
#include "pgl.h"
#include "spu2_remote.h"

extern "C" void playAttractMovie()
{
    tmpMpeg *player = new tmpMpeg;
    player->init("\\MOVIE\\GT2K45.PSS;1", 1, 12);
    player->setMode(tmpMpeg::Foreground);
    player->play(tmpMpeg::Once);
    player->fini();
    delete player;
    sceSpu2RemoteInit();
    pglResetState();
}
