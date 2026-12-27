/* Scrolling menu side-ruler drawable with damped spring motion and repeating row texture. */
#pragma implementation "side_ruler.h"

#include "control.h"
#include "side_ruler.h"
#include "pglu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

/* The quad reaches past the top of the ruler by offset, so that the image can roll. */
void SideRuler::buildVertices(float vertices[][3], float offset)
{
    vertices[0][0] = x - width * 0.5f;
    vertices[0][1] = y - height * 0.5f - offset;
    vertices[0][2] = 0.0f;
    vertices[1][0] = x + width * 0.5f;
    vertices[1][1] = y - height * 0.5f - offset;
    vertices[1][2] = 0.0f;
    vertices[2][0] = x - width * 0.5f;
    vertices[2][1] = y + height * 0.5f;
    vertices[2][2] = 0.0f;
    vertices[3][0] = x + width * 0.5f;
    vertices[3][1] = y + height * 0.5f;
    vertices[3][2] = 0.0f;
}

/* Repeats the image as often as rows says. */
void SideRuler::buildTexCoords(float uv[][2], float rows)
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][0] = getTextureRight();
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    uv[2][1] = getTextureBottom() * rows;
    uv[3][0] = getTextureRight();
    uv[3][1] = getTextureBottom() * rows;
}

/* Updates Transitive<1> state and integrates damped spring motion toward the selected row. */
void SideRuler::update()
{
    Transitive<1>::update();
    target = getRowHeight() * row;
    Motion *motion = &this->motion;
    motion->force += (target - motion->position) * 160.0f;
    float lowest = -48.0f;
    if (motion->velocity < lowest)
        motion->velocity = lowest;
    float highest = 48.0f;
    if (motion->velocity > highest)
        motion->velocity = highest;
    motion->velocity += motion->force * (1.0f / 60.0f);
    motion->velocity -= motion->velocity * (16.0f / 60.0f);
    motion->position += motion->velocity * (1.0f / 60.0f);
    motion->force = 0.0f;
}

/* The remainder of a value above 0, to 16 bits. */
static inline float wrap(float value, float period)
{
    float scale = 65536.0f / period;
    return ((int)(value * scale) & 0xffff) / scale;
}

/* Draws the vertically repeating ruler strip wrapped to the current spring position. */
void SideRuler::draw()
{
    Drawable::draw();
    pgluResetTextureState();
    pgluSetTextureRegisters(&texture->textures[image]);
    pglRequestTextureFlush();
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_REPEAT);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_REPEAT);
    unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
    packVertexColors(vertexColors);
    float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
    float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
    float rowHeight = getRowHeight();
    float offset = wrap(motion.position, rowHeight);
    buildVertices(vertices, offset);
    buildTexCoords(uv, params[0] + offset / rowHeight);
    pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_CLAMP);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_CLAMP);
}
