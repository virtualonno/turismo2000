#ifndef MENU_DRAWABLE_H
#define MENU_DRAWABLE_H

#pragma interface

#include "gt2k_menu.h"
#include "menu_script.h"
#include "pglu_texture.h"

namespace gt2k_menu { class Drawable; }

/* Drawables run this before they draw their shape, unless they are given another function. */
void applyMenuDefaultRenderState(gt2k_menu::Drawable *);

/* Shrinks the bound texture to width by height in halving steps, in the upper left corner
   of the draw buffer that it is itself read from. */
extern "C" void downsampleMenuTextureInStages(int width, int height, int srcWidth, int srcHeight);

/* Indexed by Drawable::Shape. */
extern int (gt2k_menu::Drawable::*g_menuShapeDrawers[])();

extern TexFile *g_menuTextureFile;

/* Adds to a value that stays between 0 and 1. */
#define ADD_CLAMPED(value, delta) \
    { \
        (value) += (delta); \
        if ((value) < 0.0f) \
            (value) = 0.0f; \
        if ((value) > 1.0f) \
            (value) = 1.0f; \
    }

namespace gt2k_menu {
/* Menu object with a place on the screen. Coordinates are in percent of the height of the
   screen and count from its centre: x goes from -71.4 to 71.4, y from -50 to 50. */
class Drawable : public Object {
public:
    enum Shape {
        RECTANGLE,              /* in the colours of the corners */
        IMAGE,                  /* the same with an image of the texture file */
        SHAPE_EMPTY,
        NO_SHAPE                /* there is no drawer to call */
    };

    struct Color {
        float red, green, blue, alpha;
    };

    typedef void (*DrawCallback)(Drawable *);

    int drawShape(int shape)
    {
        if (shape == NO_SHAPE)
            return 0;
        return (this->*g_menuShapeDrawers[shape])();
    }
    int isTextured() { return shape == IMAGE; }
    static unsigned int packColor(float red, float green, float blue, float alpha)
    {
        unsigned int r = (int)(red * 255.0f);
        unsigned int g = (int)(green * 255.0f);
        unsigned int b = (int)(blue * 255.0f);
        unsigned int a = (int)(alpha * 255.0f);
        return (r & 255) | ((g & 255) << 8) | ((b & 255) << 16) | (a << 24);
    }
    unsigned int packVertexColor(int corner)
    {
        return packColor(colors[corner].red, colors[corner].green, colors[corner].blue,
                         colors[corner].alpha);
    }
    int getTextureWidth()
    {
        Texture *entry = &texture->textures[image];
        return ((entry->clamp >> 14) & 0x3ff) + 1;
    }
    int getTextureHeight()
    {
        Texture *entry = &texture->textures[image];
        return ((entry->clamp >> 34) & 0x3ff) + 1;
    }
    float getScreenX()
    {
        return (x - MENU_LEFT) * (g_menuRenderState.current->width / MENU_WIDTH);
    }
    float getScreenY()
    {
        return (y - MENU_TOP) * (g_menuRenderState.current->height / MENU_HEIGHT);
    }
    float getScreenWidth() { return width * (g_menuRenderState.current->width / MENU_WIDTH); }
    float getScreenHeight() { return height * (g_menuRenderState.current->height / MENU_HEIGHT); }

    Drawable(Object *parent) : Object(parent)
    {
        shape = RECTANGLE;
        x = 0.0f;
        y = 0.0f;
        width = 100.0f;
        height = 100.0f;
        texture = 0;
        stepX = 0.0f;
        stepY = 0.0f;
        shrinkX = 0.0f;
        shrinkY = 0.0f;
        drawCallback = applyMenuDefaultRenderState;
        params[0] = 0.0f;
        params[1] = 0.0f;
        params[2] = 0.0f;
        params[3] = 0.0f;
        for (int i = 0; i < 4; ++i) {
            colors[i].red = 0.5f;
            colors[i].green = 0.5f;
            colors[i].blue = 0.5f;
            colors[i].alpha = 0.5f;
        }
    }

    void setShape(int shape) { this->shape = shape; }
    void setX(float x) { this->x = x; }
    void setY(float y) { this->y = y; }
    void setWidth(float width) { this->width = width; }
    void setHeight(float height) { this->height = height; }
    void setVertexRed(int corner, float red) { colors[corner].red = red; }
    void setVertexGreen(int corner, float green) { colors[corner].green = green; }
    void setVertexBlue(int corner, float blue) { colors[corner].blue = blue; }
    void setVertexAlpha(int corner, float alpha) { colors[corner].alpha = alpha; }
    void setTexture(TexFile *texture, int image)
    {
        this->texture = texture;
        this->image = image;
    }
    void setStepX(float stepX) { this->stepX = stepX; }
    void setStepY(float stepY) { this->stepY = stepY; }
    void setShrinkX(float shrinkX) { this->shrinkX = shrinkX; }
    void setShrinkY(float shrinkY) { this->shrinkY = shrinkY; }
    void setDrawCallback(DrawCallback drawCallback) { this->drawCallback = drawCallback; }
    void setFirstScriptSlot(float value) { params[0] = value; }
    void setSecondScriptSlot(float value) { params[1] = value; }
    void setThirdScriptSlot(float value) { params[2] = value; }
    void setFourthScriptSlot(float value) { params[3] = value; }

    void addX(float delta) { x += delta; }
    void addY(float delta) { y += delta; }
    void addWidth(float delta) { width += delta; }
    void addHeight(float delta) { height += delta; }
    void addVertexRed(int corner, float delta) { ADD_CLAMPED(colors[corner].red, delta); }
    void addVertexGreen(int corner, float delta) { ADD_CLAMPED(colors[corner].green, delta); }
    void addVertexBlue(int corner, float delta) { ADD_CLAMPED(colors[corner].blue, delta); }
    void addVertexAlpha(int corner, float delta) { ADD_CLAMPED(colors[corner].alpha, delta); }
    void addStepX(float delta) { ADD_CLAMPED(stepX, delta); }
    void addStepY(float delta) { ADD_CLAMPED(stepY, delta); }
    void addShrinkX(float delta) { ADD_CLAMPED(shrinkX, delta); }
    void addShrinkY(float delta) { ADD_CLAMPED(shrinkY, delta); }
    void addFirstScriptSlot(float delta) { params[0] += delta; }
    void addSecondScriptSlot(float delta) { params[1] += delta; }
    void addThirdScriptSlot(float delta) { params[2] += delta; }
    void addFourthScriptSlot(float delta) { params[3] += delta; }

    int getShape() { return shape; }
    float getX() { return x; }
    float getY() { return y; }
    float getWidth() { return width; }
    float getHeight() { return height; }
    float getVertexRed(int corner) { return colors[corner].red; }
    float getVertexGreen(int corner) { return colors[corner].green; }
    float getVertexBlue(int corner) { return colors[corner].blue; }
    float getVertexAlpha(int corner) { return colors[corner].alpha; }
    float getStepX() { return stepX; }
    float getStepY() { return stepY; }
    float getShrinkX() { return shrinkX; }
    float getShrinkY() { return shrinkY; }
    float getFirstScriptSlot() { return params[0]; }
    float getSecondScriptSlot() { return params[1]; }
    float getThirdScriptSlot() { return params[2]; }
    float getFourthScriptSlot() { return params[3]; }

    void prepareDownsampledQuad(float vertices[][3], float uv[][2]);
    void drawOffsetSamples(unsigned int *vertexColors, float uv[][2]);
    float getTextureRight();            /* texture coordinates of the edge of the image */
    float getTextureBottom();
    void buildVertices(float vertices[][3]);
    void buildTexCoords(float uv[][2]);
    void packVertexColors(unsigned int *vertexColors);
    int drawRectangle();                /* the drawers of the shapes */
    int drawImage();
    int drawNothing();
    virtual void draw();

    int shape;
    float x, y, width, height;          /* x and y are the centre */
    Color colors[4];                    /* upper left, upper right, lower left, lower right */
    TexFile *texture;
    int image;                          /* index in the texture file */
    float stepX, stepY;                 /* above 0: draws 16 copies, spread this far */
    float shrinkX, shrinkY;             /* above 0: draws with fewer pixels, 1 is a single one */
    DrawCallback drawCallback;          /* sets the render state */
    float params[4];                    /* their meaning depends on the class */
};

/* Runs one script. */
class ScriptTrack {
public:
    enum { UNSET = -128 };

    void setScript(const MenuScriptCommand *script)
    {
        commands = script;
        index = 0;
        repeats = UNSET;
        frames = UNSET;
        step[0] = 0.0f;
        step[1] = 0.0f;
    }
    ScriptTrack() { setScript(0); }
    ~ScriptTrack() {}
    void run(Drawable *target);         /* up to the next command that yields */

    /* One function for each opcode. They return whether the script waits for the next frame. */
    int next(const MenuScriptCommand *command, Drawable *target);
    int jump(const MenuScriptCommand *command, Drawable *target);
    int repeat(const MenuScriptCommand *command, Drawable *target);
    int restart(const MenuScriptCommand *command, Drawable *target);
    int wait(const MenuScriptCommand *command, Drawable *target);
    int finish(const MenuScriptCommand *command, Drawable *target);
    int setRect(const MenuScriptCommand *command, Drawable *target);
    int moveBy(const MenuScriptCommand *command, Drawable *target);
    int moveTo(const MenuScriptCommand *command, Drawable *target);
    int scaleBy(const MenuScriptCommand *command, Drawable *target);
    int scaleTo(const MenuScriptCommand *command, Drawable *target);
    int skip(const MenuScriptCommand *command, Drawable *target);
    int setColor(const MenuScriptCommand *command, Drawable *target);
    int setVertexColor(const MenuScriptCommand *command, Drawable *target);
    int stepColor(const MenuScriptCommand *command, Drawable *target);
    int stepVertexColors(const MenuScriptCommand *command, Drawable *target);
    int fadeToColor(const MenuScriptCommand *command, Drawable *target);
    int setShrink(const MenuScriptCommand *command, Drawable *target);
    int stepShrink(const MenuScriptCommand *command, Drawable *target);
    int setStep(const MenuScriptCommand *command, Drawable *target);
    int stepStep(const MenuScriptCommand *command, Drawable *target);
    int setParams(const MenuScriptCommand *command, Drawable *target);
    int stepParams(const MenuScriptCommand *command, Drawable *target);
    int call(const MenuScriptCommand *command, Drawable *target);

private:
    const MenuScriptCommand *commands;
    int index;
    int repeats, frames;                /* left, UNSET before the command starts to count */
    float step[4];                      /* change per frame, as the command worked it out */
};

/* Drawable that runs N scripts at the same time. */
template <int N>
class Transitive : public Drawable {
public:
    Transitive(Object *parent) : Drawable(parent)
    {
        for (int i = N - 1; i >= 0; --i)
            active[i] = 0;
        shape = SHAPE_EMPTY;
    }
    virtual void update()
    {
        for (int i = 0; i < N; ++i) {
            if (active[i]) {
                tracks[i].run(this);
                if (state)
                    return;
            }
        }
    }
    void start(const MenuScriptCommand *script, int track = 0)
    {
        tracks[track].setScript(script);
        tracks[track].run(this);
        active[track] = 1;
    }
    void stop(int track = 0) { active[track] = 0; }

    ScriptTrack tracks[N];
    int active[N];
};

template <int N>
class Rectangle : public Transitive<N> {
public:
    Rectangle(Object *parent) : Transitive<N>(parent) { shape = RECTANGLE; }
};

template <int N>
class Image : public Transitive<N> {
public:
    Image(TexFile *file, int index, Object *parent) : Transitive<N>(parent)
    {
        shape = IMAGE;
        texture = file;
        image = index;
    }
};

/* The functions of these classes stand in taiken_sequence.cpp. */
extern template struct Transitive<1>;
extern template struct Transitive<2>;
extern template struct Rectangle<1>;
extern template struct Image<1>;
extern template struct Image<2>;

}

#endif
