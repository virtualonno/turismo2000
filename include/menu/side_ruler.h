#ifndef SIDE_RULER_H
#define SIDE_RULER_H

#pragma interface

#include "menu_transitive.h"
#include "pgl.h"

namespace gt2k_menu {
/* The ruler beside the choices. It repeats its image once per row, params[0] rows in all,
   and rolls towards the selected row like a weight on a damped spring. */
class SideRuler : public Image<1> {
public:
    typedef SpringMotion Motion;

    SideRuler(TexFile *texture, int image, Object *parent) :
        Image<1>(texture, image, parent)
    {
        target = 0.0f;
        row = 0;
        motion.clear();
        shape = NO_SHAPE;
    }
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

}

static inline void openMenuScissor(float menuWidth, float menuHeight)
{
    int left = (int)(g_menuRenderState.current->width / menuWidth * 0.0f);
    int bottom = (int)(g_menuRenderState.current->height / menuHeight * 0.0f);
    int width = (int)(g_menuRenderState.current->width / menuWidth * menuWidth);
    int height = (int)(g_menuRenderState.current->height / menuHeight * menuHeight);
    pglScissor(left, bottom, width, height);
}

#endif
