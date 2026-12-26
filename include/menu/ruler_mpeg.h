#ifndef RULER_MPEG_H
#define RULER_MPEG_H

#pragma interface

#include "mpeg_image.h"
#include "side_ruler.h"

namespace gt2k_menu {
/* The movie in a row of the ruler, one half of it lit. */
class RulerMpeg : public MpegImage {
public:
    RulerMpeg(SideRuler *ruler, int row, Object *parent) : MpegImage(parent)
    {
        this->ruler = ruler;
        top = -10000.0f;
        litHalf = 0;
        this->row = row;
    }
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
