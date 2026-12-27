/* Menu Drawable geometry, staged texture downsampling, 16-tap blur sampling, and shape dispatch. */
#pragma implementation "menu_drawable.h"

#include "menu_drawable.h"
#include "app_display.h"
#include "ee_fpu.h"
#include "pglu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

/* Halves the bound texture iteratively toward (width, height) and finishes with a final scaled blit. */
extern "C" void downsampleMenuTextureInStages(int width, int height, int srcWidth, int srcHeight)
{
    int w = srcWidth;
    int h = srcHeight;

    while (width * 2 < w || height * 2 < h) {
        if (width * 2 < w && height * 2 < h) {
            pglTexRectf(0, 0, srcWidth * 0.5f, srcHeight * 0.5f,
                        0.4375f, 0.4375f, srcWidth + 0.4375f, srcHeight + 0.4375f);
            w /= 2;
            h /= 2;
        } else if (width * 2 < w) {
            pglTexRectf(0, 0, srcWidth * 0.5f, srcHeight,
                        0.4375f, 0.4375f, srcWidth + 0.4375f, srcHeight + 0.4375f);
            w /= 2;
        } else {
            pglTexRectf(0, 0, srcWidth, srcHeight * 0.5f,
                        0.4375f, 0.4375f, srcWidth + 0.4375f, srcHeight + 0.4375f);
            h /= 2;
        }
    }

    if (width < w || height < h) {
        float scaleX = (float)width / w;
        float scaleY = (float)height / h;
        w = (int)(scaleX * srcWidth);
        h = (int)(scaleY * srcHeight);
        pglTexRectf(0, 0, w, h, 0.4375f, 0.4375f,
                    srcWidth + 0.4375f, srcHeight + 0.4375f);
    }
}

/* Draws the image, or a plain white one, with fewer pixels into a buffer and makes that the
   texture. */
void Drawable::prepareDownsampledQuad(float vertices[][3], float uv[][2])
{
    int textureWidth = getTextureWidth();
    int textureHeight = getTextureHeight();
    float w = (1.0f - fourthRoot(shrinkX)) * textureWidth;
    if (w <= 1.0f)
        w = 2.0f;
    float h = (1.0f - fourthRoot(shrinkY)) * textureHeight;
    if (h <= 1.0f)
        h = 2.0f;
    int outWidth = (int)w;
    int outHeight = (int)h;

    unsigned int buffer = 0xd0000;
    pgluFlushRegisters();
    pglSetDrawFrame(buffer, PGL_PSMCT32, textureWidth, textureHeight);
    pglClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    pglClear(PGL_COLOR_BUFFER);
    pglMatrixMode(PGL_PROJECTION);
    pglPushMatrix();
    pgluLoadIdentity();
    pglOrtho(0.0f, 100.0f, 100.0f, 0.0f, 0.1f, 100.0f);
    bool textured = shape == IMAGE;
    if (textured) {
        pglTexRect(0, 0, textureWidth, textureHeight, 0, 0, textureWidth, textureHeight);
        pglColorPacked(0xffffffff);
        pglRequestTextureFlush();
        pglTexImage(0, buffer, PGL_PSMCT32, textureWidth);
        pglTexSize(textureWidth, textureHeight);
        downsampleMenuTextureInStages(outWidth, outHeight, textureWidth, textureHeight);
    } else {
        pglColorPacked(0x80808080);
        pglRect(1, 1, outWidth + 1, outHeight + 1);
    }
    pglPopMatrix();
    FrameBuffers *frames = &g_appDisplay.frames;
    frames->buffer[frames->current].bindDrawFrame();
    pglRequestTextureFlush();
    pglTexImage(0, buffer, PGL_PSMCT32, textureWidth);
    pglTexSize(textureWidth, textureHeight);

    /* The original takes the two roots again, but doesn't use them. */
    fourthRoot(shrinkX);
    float firstWidth = width;
    fourthRoot(shrinkY);
    vertices[0][0] = x - firstWidth * 0.5f - 0.0f;
    vertices[0][1] = y - height * 0.5f - 0.0f;
    vertices[0][2] = 0.0f;
    vertices[1][0] = x + width * 0.5f + 0.0f;
    vertices[1][1] = y - height * 0.5f - 0.0f;
    vertices[1][2] = 0.0f;
    vertices[2][0] = x - width * 0.5f - 0.0f;
    vertices[2][1] = y + height * 0.5f + 0.0f;
    vertices[2][2] = 0.0f;
    vertices[3][0] = x + width * 0.5f + 0.0f;
    vertices[3][1] = y + height * 0.5f + 0.0f;
    vertices[3][2] = 0.0f;
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][0] = (w - 1.0f) / textureWidth;
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    uv[2][1] = (h - 1.0f) / textureHeight;
    uv[3][0] = uv[1][0];
    uv[3][1] = uv[2][1];
}

/* Blurs the shape: draws it 16 times around its place. params[0] is the weight of a copy. */
void Drawable::drawOffsetSamples(unsigned int *vertexColors, float uv[][2])
{
    static const float offsets[16][2] = {
        { -1.5f, -1.75f }, { -1.5f, -0.75f }, { -1.5f, 0.25f }, { -1.5f, 1.25f },
        { -0.5f, -1.25f }, { -0.5f, -0.25f }, { -0.5f, 0.75f }, { -0.5f, 1.75f },
        { 0.5f, -1.75f }, { 0.5f, -0.75f }, { 0.5f, 0.25f }, { 0.5f, 1.25f },
        { 1.5f, -1.25f }, { 1.5f, -0.25f }, { 1.5f, 0.75f }, { 1.5f, 1.75f }
    };

    pglBlendFunc(PGL_BLEND_FIXED, params[0]);
    pglEnable(PGL_ALPHA_TEST);
    pglAlphaFunc(PGL_GREATER, 0.0f);
    for (int i = 0; i < 16; ++i) {
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        float dx = offsets[i][0];
        float dy = offsets[i][1];

        vertices[0][0] = x - width * 0.5f + dx * stepX;
        vertices[0][1] = y - height * 0.5f + dy * stepY;
        vertices[0][2] = 0.0f;
        vertices[1][0] = x + width * 0.5f + dx * stepX;
        vertices[1][1] = y - height * 0.5f + dy * stepY;
        vertices[1][2] = 0.0f;
        vertices[2][0] = x - width * 0.5f + dx * stepX;
        vertices[2][1] = y + height * 0.5f + dy * stepY;
        vertices[2][2] = 0.0f;
        vertices[3][0] = x + width * 0.5f + dx * stepX;
        vertices[3][1] = y + height * 0.5f + dy * stepY;
        vertices[3][2] = 0.0f;
        buildTexCoords(uv);
        pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
    }
}

/* Returns the U coordinate of the texture's right edge relative to its power-of-two width. */
float Drawable::getTextureRight()
{
    int imageWidth = getTextureWidth();
    int size = 1;

    while (size <= 1024 && size < imageWidth)
        size <<= 1;
    return (float)imageWidth / (float)size;
}

/* Returns the V coordinate of the texture's bottom edge relative to its power-of-two height. */
float Drawable::getTextureBottom()
{
    int imageHeight = getTextureHeight();
    int size = 1;

    while (size <= 1024 && size < imageHeight)
        size <<= 1;
    return (float)imageHeight / (float)size;
}

/* Builds a four-vertex triangle-strip quad centered at (x, y) with dimensions width by height. */
void Drawable::buildVertices(float vertices[][3])
{
    vertices[0][0] = x - width * 0.5f;
    vertices[0][1] = y - height * 0.5f;
    vertices[0][2] = 0.0f;
    vertices[1][0] = x + width * 0.5f;
    vertices[1][1] = y - height * 0.5f;
    vertices[1][2] = 0.0f;
    vertices[2][0] = x - width * 0.5f;
    vertices[2][1] = y + height * 0.5f;
    vertices[2][2] = 0.0f;
    vertices[3][0] = x + width * 0.5f;
    vertices[3][1] = y + height * 0.5f;
    vertices[3][2] = 0.0f;
}

/* Populates quad UV coordinates spanning (0, 0) to (getTextureRight(), getTextureBottom()). */
void Drawable::buildTexCoords(float uv[][2])
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][0] = getTextureRight();
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    uv[2][1] = getTextureBottom();
    uv[3][0] = getTextureRight();
    uv[3][1] = getTextureBottom();
}

/* Packs all four corner RGBA colors into 32-bit GS vertex color words. */
void Drawable::packVertexColors(unsigned int *vertexColors)
{
    vertexColors[0] = packVertexColor(0);
    vertexColors[1] = packVertexColor(1);
    vertexColors[2] = packVertexColor(2);
    vertexColors[3] = packVertexColor(3);
}

/* Draws an untextured rectangle using offset blur, downsampling, or a direct colored quad. */
int Drawable::drawRectangle()
{
    unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
    packVertexColors(vertexColors);

    if (stepX > 0.0f || stepY > 0.0f) {
        drawOffsetSamples(vertexColors, 0);
    } else if (shrinkX > 0.0f || shrinkY > 0.0f) {
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
        prepareDownsampledQuad(vertices, uv);
        pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
    } else {
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        buildVertices(vertices);
        pglTriangleStrip(vertices[0], 0, vertexColors, 0, 4);
    }
    return 1;
}

/* Binds the drawable's texture and draws it via offset blur, downsampling, or a textured quad. */
int Drawable::drawImage()
{
    unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
    packVertexColors(vertexColors);
    pgluSetTextureRegisters(&texture->textures[image]);
    pglRequestTextureFlush();

    if (stepX > 0.0f || stepY > 0.0f) {
        drawOffsetSamples(vertexColors, (float (*)[2])pglAllocatePacket(2));
    } else if (shrinkX > 0.0f || shrinkY > 0.0f) {
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
        prepareDownsampledQuad(vertices, uv);
        pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
    } else {
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
        buildVertices(vertices);
        buildTexCoords(uv);
        pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
    }
    return 1;
}

int Drawable::drawNothing()
{
    return 1;
}

/* Resets PGL alpha, blend, depth, color mask, and texture parameters to menu defaults. */
void applyMenuDefaultRenderState(gt2k_menu::Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglAlphaFunc(PGL_GREATER, 1.0f);
    pglDisable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglDisable(PGL_DEPTH_TEST);
    pglDepthFunc(PGL_LEQUAL);
    pglColorMask(1, 1, 1, 1);
    pglTexParameter(PGL_TEXTURE_HAS_ALPHA, 1);
    pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
}

/* Runs any installed draw callback and dispatches to the shape drawer table when shape != NO_SHAPE. */
void Drawable::draw()
{
    if (drawCallback)
        drawCallback(this);
    int shape = this->shape;
    if (shape != NO_SHAPE)
        (this->*g_menuShapeDrawers[shape])();
}

int (Drawable::*g_menuShapeDrawers[])() = {
    &Drawable::drawRectangle,
    &Drawable::drawImage,
    &Drawable::drawNothing,
};
