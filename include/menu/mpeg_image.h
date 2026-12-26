#ifndef MPEG_IMAGE_H
#define MPEG_IMAGE_H

#pragma interface

#include "menu_transitive.h"

namespace gt2k_menu {
/* Shows the movie. */
class MpegImage : public Transitive<1> {
public:
    MpegImage(Object *parent) : Transitive<1>(parent)
    {
        shape = SHAPE_EMPTY;
    }
    void buildTexCoords(float uv[][2]);
    virtual void draw();
};

}

#endif
