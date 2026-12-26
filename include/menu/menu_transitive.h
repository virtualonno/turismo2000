#ifndef MENU_TRANSITIVE_H
#define MENU_TRANSITIVE_H

#include "menu_drawable.h"

namespace gt2k_menu {
/* Damped spring motion state used by SideRuler. */
struct SpringMotion {
    float force, velocity, position;

    void clear()
    {
        force = 0.0f;
        velocity = 0.0f;
        position = 0.0f;
    }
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

}

#endif
