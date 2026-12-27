/* RulerMpeg renders the menu movie as two lit/dim halves that follow the SideRuler row position. */
#pragma implementation "ruler_mpeg.h"

#include "menu_movie.h"
#include "ruler_mpeg.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

void RulerMpeg::draw()
{
    y = -(ruler->motion.position - ruler->height / ruler->getEffectX() * row) + params[0];
    if (y < top)
        y = top;

    if (g_menuMovie.update()) {
        Drawable::draw();
        g_menuMovie.upload();
        for (int half = 0; half < 2; ++half) {
            unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
            if (half == litHalf) {
                packVertexColors(vertexColors);
            } else {
                vertexColors[0] = packColor(0.2f, 0.2f, 0.2f, colors[0].alpha);
                vertexColors[1] = packColor(0.2f, 0.2f, 0.2f, colors[1].alpha);
                vertexColors[2] = packColor(0.2f, 0.2f, 0.2f, colors[2].alpha);
                vertexColors[3] = packColor(0.2f, 0.2f, 0.2f, colors[3].alpha);
            }
            float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
            buildVertices(vertices);
            float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
            buildTexCoords(uv);
            if (half == 0) {
                vertices[1][0] -= width * 0.5f;
                vertices[3][0] -= width * 0.5f;
                float u = (float)g_menuMovie.width / g_menuMovie.textureWidth * 0.5f;
                uv[1][0] -= u;
                uv[3][0] -= u;
            } else {
                vertices[0][0] += width * 0.5f;
                vertices[2][0] += width * 0.5f;
                float u = (float)g_menuMovie.width / g_menuMovie.textureWidth * 0.5f;
                uv[0][0] += u;
                uv[2][0] += u;
            }
            pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
        }
        g_menuMovie.releaseTexture();
    }
    openMenuScissor(MENU_WIDTH, MENU_HEIGHT);
}
