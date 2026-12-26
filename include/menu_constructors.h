#ifndef MENU_CONSTRUCTORS_H
#define MENU_CONSTRUCTORS_H

/* The constructors of the menu classes once more, inline, for the code that makes the
   objects. The unit of each class has the same constructor as a function. */

#include "menu_widgets.h"

namespace gt2k_menu {
inline Timer::Timer(Object *parent, Callback callback, float seconds) : Object(parent)
{
    this->callback = callback;
    frames = (int)(seconds * 60.0f);
}

inline CameraMan::CameraMan(Object *parent) : Transitive<1>(parent)
{
}

inline Model::Model(int number, Object *parent) : Transitive<1>(parent)
{
    this->number = number;
}

inline Blur2D::Blur2D(Object *parent) : Transitive<1>(parent)
{
    shape = SHAPE_EMPTY;
}

inline PeakLight::PeakLight(Object *parent) : Transitive<1>(parent)
{
    shape = NO_SHAPE;
}

inline MpegImage::MpegImage(Object *parent) : Transitive<1>(parent)
{
    shape = SHAPE_EMPTY;
}

inline SideRuler::SideRuler(TexFile *texture, int image, Object *parent) :
    Image<1>(texture, image, parent)
{
    target = 0.0f;
    row = 0;
    motion.clear();
    shape = NO_SHAPE;
}

inline RulerUnit::RulerUnit(TexFile *texture, int image, SideRuler *ruler, int row, Object *parent)
    : Image<1>(texture, image, parent)
{
    this->ruler = ruler;
    this->row = row;
    selected = 0;
}

inline SelectColorUnit::SelectColorUnit(TexFile *texture, int image, SideRuler *ruler, int row,
                                        Object *parent) :
    Object(parent), swatch(0), name(texture, image, 0)
{
    this->ruler = ruler;
    this->row = row;
}

}

#endif
