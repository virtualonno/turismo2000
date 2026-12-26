#ifndef SELECT_COLOR_UNIT_H
#define SELECT_COLOR_UNIT_H

#pragma interface

#include "side_ruler.h"

namespace gt2k_menu {
/* A colour of the car: a swatch and its name in a row of the ruler. */
class SelectColorUnit : public Object {
public:
    SelectColorUnit(TexFile *texture, int image, SideRuler *ruler, int row, Object *parent) :
        Object(parent), swatch(0), name(texture, image, 0)
    {
        this->ruler = ruler;
        this->row = row;
    }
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

}

#endif
