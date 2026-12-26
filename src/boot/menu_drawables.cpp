#include "app_display.h"
#include "ee_fpu.h"
#include "literals.h"
#include "menu_drawable.h"
#include "menu_type_info.h"
#include "pglu.h"

using namespace gt2k_menu;

extern const float g_menuQuadSampleOffsets[][2];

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
    pglBlendFunc(PGL_BLEND_FIXED, params[0]);
    pglEnable(PGL_ALPHA_TEST);
    pglAlphaFunc(PGL_GREATER, 0.0f);
    for (int i = 0; i < 16; ++i) {
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        float dx = g_menuQuadSampleOffsets[i][0];
        float dy = g_menuQuadSampleOffsets[i][1];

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

float Drawable::getTextureRight()
{
    int imageWidth = getTextureWidth();
    int size = 1;

    while (size <= 1024 && size < imageWidth)
        size <<= 1;
    return (float)imageWidth / (float)size;
}

float Drawable::getTextureBottom()
{
    int imageHeight = getTextureHeight();
    int size = 1;

    while (size <= 1024 && size < imageHeight)
        size <<= 1;
    return (float)imageHeight / (float)size;
}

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

void Drawable::packVertexColors(unsigned int *vertexColors)
{
    vertexColors[0] = packVertexColor(0);
    vertexColors[1] = packVertexColor(1);
    vertexColors[2] = packVertexColor(2);
    vertexColors[3] = packVertexColor(3);
}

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

void Drawable::draw()
{
    if (drawCallback)
        drawCallback(this);
    int shape = this->shape;
    if (shape != NO_SHAPE)
        (this->*g_menuShapeDrawers[shape])();
}

/* The compiler's copies of the inline members. */

extern "C" float getMenuDrawableFourthScriptSlot(Drawable *drawable)
    __asm__("getParam3__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableFourthScriptSlot(Drawable *drawable)
{
    return drawable->getFourthScriptSlot();
}

extern "C" float getMenuDrawableThirdScriptSlot(Drawable *drawable)
    __asm__("getParam2__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableThirdScriptSlot(Drawable *drawable)
{
    return drawable->getThirdScriptSlot();
}

extern "C" float getMenuDrawableSecondScriptSlot(Drawable *drawable)
    __asm__("getParam1__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableSecondScriptSlot(Drawable *drawable)
{
    return drawable->getSecondScriptSlot();
}

extern "C" float getMenuDrawableFirstScriptSlot(Drawable *drawable)
    __asm__("getParam0__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableFirstScriptSlot(Drawable *drawable)
{
    return drawable->getFirstScriptSlot();
}

extern "C" float getMenuDrawableShrinkY(Drawable *drawable)
    __asm__("getShrinkY__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableShrinkY(Drawable *drawable)
{
    return drawable->getShrinkY();
}

extern "C" float getMenuDrawableShrinkX(Drawable *drawable)
    __asm__("getShrinkX__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableShrinkX(Drawable *drawable)
{
    return drawable->getShrinkX();
}

extern "C" float getMenuDrawableStepY(Drawable *drawable)
    __asm__("getStepY__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableStepY(Drawable *drawable)
{
    return drawable->getStepY();
}

extern "C" float getMenuDrawableStepX(Drawable *drawable)
    __asm__("getStepX__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableStepX(Drawable *drawable)
{
    return drawable->getStepX();
}

extern "C" float getMenuDrawableVertexAlpha(Drawable *drawable, int corner)
    __asm__("getVertexAlpha__Q29gt2k_menu8Drawablei");
extern "C" float getMenuDrawableVertexAlpha(Drawable *drawable, int corner)
{
    return drawable->getVertexAlpha(corner);
}

extern "C" float getMenuDrawableVertexBlue(Drawable *drawable, int corner)
    __asm__("getVertexBlue__Q29gt2k_menu8Drawablei");
extern "C" float getMenuDrawableVertexBlue(Drawable *drawable, int corner)
{
    return drawable->getVertexBlue(corner);
}

extern "C" float getMenuDrawableVertexGreen(Drawable *drawable, int corner)
    __asm__("getVertexGreen__Q29gt2k_menu8Drawablei");
extern "C" float getMenuDrawableVertexGreen(Drawable *drawable, int corner)
{
    return drawable->getVertexGreen(corner);
}

extern "C" float getMenuDrawableVertexRed(Drawable *drawable, int corner)
    __asm__("getVertexRed__Q29gt2k_menu8Drawablei");
extern "C" float getMenuDrawableVertexRed(Drawable *drawable, int corner)
{
    return drawable->getVertexRed(corner);
}

extern "C" float getMenuDrawableHeight(Drawable *drawable)
    __asm__("getHeight__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableHeight(Drawable *drawable)
{
    return drawable->getHeight();
}

extern "C" float getMenuDrawableWidth(Drawable *drawable)
    __asm__("getWidth__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableWidth(Drawable *drawable)
{
    return drawable->getWidth();
}

extern "C" float getMenuDrawableY(Drawable *drawable) __asm__("getY__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableY(Drawable *drawable)
{
    return drawable->getY();
}

extern "C" float getMenuDrawableX(Drawable *drawable) __asm__("getX__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableX(Drawable *drawable)
{
    return drawable->getX();
}

extern "C" int getMenuDrawableShape(Drawable *drawable) __asm__("getShape__Q29gt2k_menu8Drawable");
extern "C" int getMenuDrawableShape(Drawable *drawable)
{
    return drawable->getShape();
}

extern "C" void addMenuDrawableFourthScriptSlot(Drawable *drawable, float delta)
    __asm__("addParam3__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableFourthScriptSlot(Drawable *drawable, float delta)
{
    drawable->addFourthScriptSlot(delta);
}

extern "C" void addMenuDrawableThirdScriptSlot(Drawable *drawable, float delta)
    __asm__("addParam2__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableThirdScriptSlot(Drawable *drawable, float delta)
{
    drawable->addThirdScriptSlot(delta);
}

extern "C" void addMenuDrawableSecondScriptSlot(Drawable *drawable, float delta)
    __asm__("addParam1__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableSecondScriptSlot(Drawable *drawable, float delta)
{
    drawable->addSecondScriptSlot(delta);
}

extern "C" void addMenuDrawableFirstScriptSlot(Drawable *drawable, float delta)
    __asm__("addParam0__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableFirstScriptSlot(Drawable *drawable, float delta)
{
    drawable->addFirstScriptSlot(delta);
}

extern "C" void addMenuDrawableShrinkY(Drawable *drawable, float delta)
    __asm__("addShrinkY__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableShrinkY(Drawable *drawable, float delta)
{
    drawable->addShrinkY(delta);
}

extern "C" void addMenuDrawableShrinkX(Drawable *drawable, float delta)
    __asm__("addShrinkX__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableShrinkX(Drawable *drawable, float delta)
{
    drawable->addShrinkX(delta);
}

extern "C" void addMenuDrawableStepY(Drawable *drawable, float delta)
    __asm__("addStepY__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableStepY(Drawable *drawable, float delta)
{
    drawable->addStepY(delta);
}

extern "C" void addMenuDrawableStepX(Drawable *drawable, float delta)
    __asm__("addStepX__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableStepX(Drawable *drawable, float delta)
{
    drawable->addStepX(delta);
}

extern "C" void addMenuDrawableVertexAlpha(Drawable *drawable, int corner, float delta)
    __asm__("addVertexAlpha__Q29gt2k_menu8Drawableif");
extern "C" void addMenuDrawableVertexAlpha(Drawable *drawable, int corner, float delta)
{
    drawable->addVertexAlpha(corner, delta);
}

extern "C" void addMenuDrawableVertexBlue(Drawable *drawable, int corner, float delta)
    __asm__("addVertexBlue__Q29gt2k_menu8Drawableif");
extern "C" void addMenuDrawableVertexBlue(Drawable *drawable, int corner, float delta)
{
    drawable->addVertexBlue(corner, delta);
}

extern "C" void addMenuDrawableVertexGreen(Drawable *drawable, int corner, float delta)
    __asm__("addVertexGreen__Q29gt2k_menu8Drawableif");
extern "C" void addMenuDrawableVertexGreen(Drawable *drawable, int corner, float delta)
{
    drawable->addVertexGreen(corner, delta);
}

extern "C" void addMenuDrawableVertexRed(Drawable *drawable, int corner, float delta)
    __asm__("addVertexRed__Q29gt2k_menu8Drawableif");
extern "C" void addMenuDrawableVertexRed(Drawable *drawable, int corner, float delta)
{
    drawable->addVertexRed(corner, delta);
}

extern "C" void addMenuDrawableHeight(Drawable *drawable, float delta)
    __asm__("addHeight__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableHeight(Drawable *drawable, float delta)
{
    drawable->addHeight(delta);
}

extern "C" void addMenuDrawableWidth(Drawable *drawable, float delta)
    __asm__("addWidth__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableWidth(Drawable *drawable, float delta)
{
    drawable->addWidth(delta);
}

extern "C" void addMenuDrawableY(Drawable *drawable, float delta)
    __asm__("addY__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableY(Drawable *drawable, float delta)
{
    drawable->addY(delta);
}

extern "C" void addMenuDrawableX(Drawable *drawable, float delta)
    __asm__("addX__Q29gt2k_menu8Drawablef");
extern "C" void addMenuDrawableX(Drawable *drawable, float delta)
{
    drawable->addX(delta);
}

extern "C" void setMenuDrawableFourthScriptSlot(Drawable *drawable, float value)
    __asm__("setParam3__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableFourthScriptSlot(Drawable *drawable, float value)
{
    drawable->setFourthScriptSlot(value);
}

extern "C" void setMenuDrawableThirdScriptSlot(Drawable *drawable, float value)
    __asm__("setParam2__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableThirdScriptSlot(Drawable *drawable, float value)
{
    drawable->setThirdScriptSlot(value);
}

extern "C" void setMenuDrawableSecondScriptSlot(Drawable *drawable, float value)
    __asm__("setParam1__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableSecondScriptSlot(Drawable *drawable, float value)
{
    drawable->setSecondScriptSlot(value);
}

extern "C" void setMenuDrawableFirstScriptSlot(Drawable *drawable, float value)
    __asm__("setParam0__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableFirstScriptSlot(Drawable *drawable, float value)
{
    drawable->setFirstScriptSlot(value);
}

extern "C" void setMenuDrawableDrawCallback(Drawable *drawable,
                                            Drawable::DrawCallback drawCallback)
    __asm__("setDrawCallback__Q29gt2k_menu8DrawablePFPQ29gt2k_menu8Drawable_v");
extern "C" void setMenuDrawableDrawCallback(Drawable *drawable,
                                            Drawable::DrawCallback drawCallback)
{
    drawable->setDrawCallback(drawCallback);
}

extern "C" void setMenuDrawableShrinkY(Drawable *drawable, float shrinkY)
    __asm__("setShrinkY__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableShrinkY(Drawable *drawable, float shrinkY)
{
    drawable->setShrinkY(shrinkY);
}

extern "C" void setMenuDrawableShrinkX(Drawable *drawable, float shrinkX)
    __asm__("setShrinkX__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableShrinkX(Drawable *drawable, float shrinkX)
{
    drawable->setShrinkX(shrinkX);
}

extern "C" void setMenuDrawableStepY(Drawable *drawable, float stepY)
    __asm__("setStepY__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableStepY(Drawable *drawable, float stepY)
{
    drawable->setStepY(stepY);
}

extern "C" void setMenuDrawableStepX(Drawable *drawable, float stepX)
    __asm__("setStepX__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableStepX(Drawable *drawable, float stepX)
{
    drawable->setStepX(stepX);
}

extern "C" void setMenuDrawableTexture(Drawable *drawable, TexFile *texture, int image)
    __asm__("setTexture__Q29gt2k_menu8DrawableP7TexFilei");
extern "C" void setMenuDrawableTexture(Drawable *drawable, TexFile *texture, int image)
{
    drawable->setTexture(texture, image);
}

extern "C" void setMenuDrawableVertexAlpha(Drawable *drawable, int corner, float alpha)
    __asm__("setVertexAlpha__Q29gt2k_menu8Drawableif");
extern "C" void setMenuDrawableVertexAlpha(Drawable *drawable, int corner, float alpha)
{
    drawable->setVertexAlpha(corner, alpha);
}

extern "C" void setMenuDrawableVertexBlue(Drawable *drawable, int corner, float blue)
    __asm__("setVertexBlue__Q29gt2k_menu8Drawableif");
extern "C" void setMenuDrawableVertexBlue(Drawable *drawable, int corner, float blue)
{
    drawable->setVertexBlue(corner, blue);
}

extern "C" void setMenuDrawableVertexGreen(Drawable *drawable, int corner, float green)
    __asm__("setVertexGreen__Q29gt2k_menu8Drawableif");
extern "C" void setMenuDrawableVertexGreen(Drawable *drawable, int corner, float green)
{
    drawable->setVertexGreen(corner, green);
}

extern "C" void setMenuDrawableVertexRed(Drawable *drawable, int corner, float red)
    __asm__("setVertexRed__Q29gt2k_menu8Drawableif");
extern "C" void setMenuDrawableVertexRed(Drawable *drawable, int corner, float red)
{
    drawable->setVertexRed(corner, red);
}

extern "C" void setMenuDrawableHeight(Drawable *drawable, float height)
    __asm__("setHeight__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableHeight(Drawable *drawable, float height)
{
    drawable->setHeight(height);
}

extern "C" void setMenuDrawableWidth(Drawable *drawable, float width)
    __asm__("setWidth__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableWidth(Drawable *drawable, float width)
{
    drawable->setWidth(width);
}

extern "C" void setMenuDrawableY(Drawable *drawable, float y)
    __asm__("setY__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableY(Drawable *drawable, float y)
{
    drawable->setY(y);
}

extern "C" void setMenuDrawableX(Drawable *drawable, float x)
    __asm__("setX__Q29gt2k_menu8Drawablef");
extern "C" void setMenuDrawableX(Drawable *drawable, float x)
{
    drawable->setX(x);
}

extern "C" void setMenuDrawableShape(Drawable *drawable, int shape)
    __asm__("setShape__Q29gt2k_menu8Drawablei");
extern "C" void setMenuDrawableShape(Drawable *drawable, int shape)
{
    drawable->setShape(shape);
}

extern "C" Drawable *constructMenuDrawable(Drawable *drawable, Object *parent)
    __asm__("__Q29gt2k_menu8DrawablePQ29gt2k_menu6Object");
extern "C" Drawable *constructMenuDrawable(Drawable *drawable, Object *parent)
{
    return ::new (drawable) Drawable(parent);
}

extern "C" float getMenuDrawableScreenHeight(Drawable *drawable)
    __asm__("getScreenHeight__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableScreenHeight(Drawable *drawable)
{
    return drawable->getScreenHeight();
}

extern "C" float getMenuDrawableScreenWidth(Drawable *drawable)
    __asm__("getScreenWidth__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableScreenWidth(Drawable *drawable)
{
    return drawable->width * (g_menuRenderState.current->width / g_litMenuWidthCopy1);
}

extern "C" float getMenuDrawableScreenY(Drawable *drawable)
    __asm__("getScreenY__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableScreenY(Drawable *drawable)
{
    return drawable->getScreenY();
}

extern "C" float getMenuDrawableScreenX(Drawable *drawable)
    __asm__("getScreenX__Q29gt2k_menu8Drawable");
extern "C" float getMenuDrawableScreenX(Drawable *drawable)
{
    return (drawable->x - g_litMenuLeft) *
        (g_menuRenderState.current->width / g_litMenuWidthCopy2);
}

extern "C" int getMenuDrawableTextureHeight(Drawable *drawable)
    __asm__("getTextureHeight__Q29gt2k_menu8Drawable");
extern "C" int getMenuDrawableTextureHeight(Drawable *drawable)
{
    return drawable->getTextureHeight();
}

extern "C" int getMenuDrawableTextureWidth(Drawable *drawable)
    __asm__("getTextureWidth__Q29gt2k_menu8Drawable");
extern "C" int getMenuDrawableTextureWidth(Drawable *drawable)
{
    return drawable->getTextureWidth();
}

extern "C" unsigned int packMenuDrawableVertexColor(Drawable *drawable, int corner)
    __asm__("packVertexColor__Q29gt2k_menu8Drawablei");
extern "C" unsigned int packMenuDrawableVertexColor(Drawable *drawable, int corner)
{
    return drawable->packVertexColor(corner);
}

extern "C" unsigned int packMenuColor(float red, float green, float blue, float alpha)
    __asm__("packColor__Q29gt2k_menu8Drawableffff");
extern "C" unsigned int packMenuColor(float red, float green, float blue, float alpha)
{
    return Drawable::packColor(red, green, blue, alpha);
}

extern "C" int isMenuDrawableTextured(Drawable *drawable)
    __asm__("isTextured__Q29gt2k_menu8Drawable");
extern "C" int isMenuDrawableTextured(Drawable *drawable)
{
    return drawable->isTextured();
}

extern "C" int drawMenuDrawableShape(Drawable *drawable, int shape)
    __asm__("drawShape__Q29gt2k_menu8Drawablei");
extern "C" int drawMenuDrawableShape(Drawable *drawable, int shape)
{
    return drawable->drawShape(shape);
}

/* The functions that the compiler writes for the class. */

extern const char g_menuDrawableTypeName[];

extern "C" int *getMenuDrawableTypeInfo()
{
    if (!__tiQ29gt2k_menu8Drawable[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu8Drawable, g_menuDrawableTypeName, (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu8Drawable;
}

extern "C" void destroyMenuDrawable(Drawable *drawable, int flags)
    __asm__("_$_Q29gt2k_menu8Drawable");
extern "C" void destroyMenuDrawable(Drawable *drawable, int flags)
{
    drawable->Drawable::~Drawable();
    if (flags & 1)
        Object::operator delete(drawable);
}
