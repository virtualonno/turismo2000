#ifndef MENU_MOVIE_H
#define MENU_MOVIE_H

#include "background_surface.h"
#ifdef __cplusplus
#include "movie_player.h"
#else
struct tmpMpeg;
#endif

/* The movie behind the menu. Its decoder runs in the background; every second frame the
   menu takes the next picture and uploads it to a texture for the quads that show it. */
#ifdef __cplusplus
struct MenuMovie : BackgroundSurface {
    int active;                 /* the texture has GS memory */
    unsigned int *picture, *lastPicture;
    int repeat;                 /* tmpMpeg::Repeat */
    int textureWidth, textureHeight;
    int tick;
    int pictureWidth, pictureHeight;
    struct tmpMpeg *player;

    ~MenuMovie()
    {
        if (player)
            player->fini();
        delete player;
    }

    void open(const char *name, int width, int height, int audio, int repeat);
    void upload();
    void releaseTexture();

    int stop() { return player->command(tmpMpeg::Stop, 0); }
    int stopped() { return player->command(tmpMpeg::QueryState, 0) == tmpMpeg::Finished; }

    /* Returns the picture to show, 0 while there is none yet. */
    unsigned int *update()
    {
        if (!player)
            return 0;
        if (tick == 0) {
            if (picture)
                player->display->releasePicture();
            picture = player->display->getPicture();
            ++tick;
        } else if (++tick >= 2) {
            tick = 0;
        }
        if (picture)
            lastPicture = picture;
        return lastPicture;
    }
};
#else
struct MenuMovie {
    struct BackgroundSurface surface;
    int active;                 /* the texture has GS memory */
    unsigned int *picture, *lastPicture;
    int repeat;                 /* tmpMpeg::Repeat */
    int textureWidth, textureHeight;
    int tick;
    int pictureWidth, pictureHeight;
    struct tmpMpeg *player;
};
#endif

#ifdef __cplusplus
extern "C" {
#endif
extern struct MenuMovie g_menuMovie;
#ifdef __cplusplus
}
#endif

#endif
