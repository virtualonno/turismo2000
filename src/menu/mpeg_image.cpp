#pragma implementation "mpeg_image.h"

#include "menu_movie.h"
#include "mpeg_image.h"
#include "pgl.h"
#include "vtable.h"

/* Menu MPEG image renderer and texture-coordinate builder. */
EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

/* Converts the movie dimensions to normalized texture coordinates. */
void MpegImage::buildTexCoords(float uv[][2])
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    float right = (float)g_menuMovie.width / g_menuMovie.textureWidth;
    float bottom = (float)g_menuMovie.height / g_menuMovie.textureHeight;
    uv[1][0] = right;
    uv[2][1] = bottom;
    uv[3][0] = right;
    uv[3][1] = bottom;
}

/* Updates the menu movie, uploads its frame, and draws the textured quad. */
void MpegImage::draw()
{
    if (g_menuMovie.update()) {
        Drawable::draw();
        g_menuMovie.upload();
        unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
        packVertexColors(vertexColors);
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        buildVertices(vertices);
        float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
        buildTexCoords(uv);
        pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
        pglRequestTextureFlush();
        g_menuMovie.releaseTexture();
    }
}
