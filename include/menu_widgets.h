#ifndef MENU_WIDGETS_H
#define MENU_WIDGETS_H

#pragma interface

#include "menu_drawable.h"
#include "pgl.h"

/* The constructors of these classes are functions in the unit of the class. Code that makes
   such objects includes menu_constructors.h, which has them inline. */

static inline void openMenuScissor(float menuWidth, float menuHeight)
{
    int left = (int)(g_menuRenderState.current->width / menuWidth * 0.0f);
    int bottom = (int)(g_menuRenderState.current->height / menuHeight * 0.0f);
    int width = (int)(g_menuRenderState.current->width / menuWidth * menuWidth);
    int height = (int)(g_menuRenderState.current->height / menuHeight * menuHeight);
    pglScissor(left, bottom, width, height);
}

namespace gt2k_menu {
/* Calls a function after a while and finishes. */
class Timer : public Object {
public:
    typedef void (*Callback)(Object *);

    Timer(Object *parent, Callback callback, float seconds);
    virtual void update();

    Callback callback;
    int frames;
};

/* Moves the camera that looks at the car. Its x is the distance between them. */
class CameraMan : public Transitive<1> {
public:
    CameraMan(Object *parent);
    void setCameraAngles();
    virtual void update();
};

/* Draws the car. params[0] and params[1] blur the picture sideways and upwards, params[2]
   above 0 shows the reflection in the floor. */
class Model : public Transitive<1> {
public:
    Model(int number, Object *parent);
    virtual void update();
    virtual void draw();

    int number;                 /* always 0, nothing reads it */
};

/* Blurs what has been drawn so far. The width and height say how far. */
class Blur2D : public Transitive<1> {
public:
    Blur2D(Object *parent);
    virtual void draw();
};

/* Disc of light in the colour of the screen behind it. params[0] and params[1] are half the
   size of the part of the screen that it takes the colour from, in pixels; params[2] is how
   often it is drawn. */
class PeakLight : public Transitive<1> {
public:
    PeakLight(Object *parent);
    virtual void draw();
};

/* Shows the movie. */
class MpegImage : public Transitive<1> {
public:
    MpegImage(Object *parent);
    void buildTexCoords(float uv[][2]);
    virtual void draw();
};

/* The ruler beside the choices. It repeats its image once per row, params[0] rows in all,
   and rolls towards the selected row like a weight on a damped spring. */
class SideRuler : public Image<1> {
public:
    struct Motion {
        float force, velocity, position;

        void clear()
        {
            force = 0.0f;
            velocity = 0.0f;
            position = 0.0f;
        }
    };

    SideRuler(TexFile *texture, int image, Object *parent);
    Motion *getMotion() { return &motion; }
    int getRow() { return row; }
    void setRow(int row) { this->row = row; }
    float getRowHeight() { return height / params[0]; }
    float getRowY(int row, float y) { return y - motion.position + height / params[0] * row; }
    void snap()
    {
        Motion *motion = getMotion();
        motion->clear();
        motion->position = target;
    }
    void buildVertices(float vertices[][3], float offset);
    void buildTexCoords(float uv[][2], float rows);
    virtual void update();
    virtual void draw();

    float target;               /* position of the selected row */
    Motion motion;
    int row;
};

/* Image in a row of the ruler, that rolls with it. params[0] is its y in that row. */
class RulerUnit : public Image<1> {
public:
    RulerUnit(TexFile *texture, int image, SideRuler *ruler, int row, Object *parent);
    void select() { selected = 1; }
    void deselect() { selected = 0; }
    virtual void draw();

    SideRuler *ruler;
    int row;
    int selected;               /* drawn half as large again */
};

/* A colour of the car: a swatch and its name in a row of the ruler. */
class SelectColorUnit : public Object {
public:
    SelectColorUnit(TexFile *texture, int image, SideRuler *ruler, int row, Object *parent);
    void startSwatch(const MenuScriptCommand *script) { swatch.start(script); }
    void startName(const MenuScriptCommand *script) { name.start(script); }
    void start(const MenuScriptCommand *swatchScript, const MenuScriptCommand *nameScript)
    {
        startSwatch(swatchScript);
        startName(nameScript);
    }
    void stop()
    {
        swatch.stop();
        name.stop();
    }
    void setDrawCallbacks(Drawable::DrawCallback swatchCallback,
                          Drawable::DrawCallback nameCallback)
    {
        swatch.drawCallback = swatchCallback;
        name.drawCallback = nameCallback;
    }
    void setSwatchColor(float red, float green, float blue)
    {
        for (int i = 0; i < 4; ++i) {
            swatch.colors[i].red = red;
            swatch.colors[i].green = green;
            swatch.colors[i].blue = blue;
        }
    }
    void setSwatchGradient(float topRed, float topGreen, float topBlue,
                           float bottomRed, float bottomGreen, float bottomBlue)
    {
        swatch.colors[0].red = topRed;
        swatch.colors[0].green = topGreen;
        swatch.colors[0].blue = topBlue;
        swatch.colors[1].red = topRed;
        swatch.colors[1].green = topGreen;
        swatch.colors[1].blue = topBlue;
        swatch.colors[2].red = bottomRed;
        swatch.colors[2].green = bottomGreen;
        swatch.colors[2].blue = bottomBlue;
        swatch.colors[3].red = bottomRed;
        swatch.colors[3].green = bottomGreen;
        swatch.colors[3].blue = bottomBlue;
    }
    virtual void update();
    virtual void draw();

    Rectangle<1> swatch;
    Image<1> name;
    SideRuler *ruler;
    int row;
};

/* The movie in a row of the ruler, one half of it lit. */
class RulerMpeg : public MpegImage {
public:
    RulerMpeg(SideRuler *ruler, int row, Object *parent);
    void setTop(float top) { this->top = top; }
    void setLitHalf(int half) { litHalf = half; }
    virtual void draw();

    SideRuler *ruler;
    float top;                  /* the row does not roll above this y */
    int litHalf;                /* 0 left, 1 right */
    int row;
};

}

#endif
