#include "menu_type_info.h"
#include "menu_widgets.h"

using namespace gt2k_menu;

void SelectColorUnit::update()
{
    swatch.update();
    name.update();
}

void SelectColorUnit::draw()
{
    float rows = ruler->params[0];
    float y = -(ruler->motion.position - ruler->height / rows * row);

    /* Nothing to draw while both parts are further from the middle than their height. */
    Drawable *part = &swatch;
    if (y < -part->height || y > part->height) {
        part = &name;
        if (y < -part->height || y > part->height)
            return;
    }

    Drawable *first = &swatch;
    Drawable *second = &name;
    first->y = y + first->params[0];
    second->y = y + second->params[0];
    first->Drawable::draw();
    second->Drawable::draw();
    openMenuScissor(MENU_WIDTH, MENU_HEIGHT);
}

/* The compiler's copies of the inline members. */

extern "C" void setMenuSwatchGradient(SelectColorUnit *unit, float topRed, float topGreen,
                                      float topBlue, float bottomRed, float bottomGreen,
                                      float bottomBlue)
    __asm__("setSwatchGradient__Q29gt2k_menu15SelectColorUnitffffff");
extern "C" void setMenuSwatchGradient(SelectColorUnit *unit, float topRed, float topGreen,
                                      float topBlue, float bottomRed, float bottomGreen,
                                      float bottomBlue)
{
    unit->setSwatchGradient(topRed, topGreen, topBlue, bottomRed, bottomGreen, bottomBlue);
}

extern "C" void setMenuSwatchColor(SelectColorUnit *unit, float red, float green, float blue)
    __asm__("setSwatchColor__Q29gt2k_menu15SelectColorUnitfff");
extern "C" void setMenuSwatchColor(SelectColorUnit *unit, float red, float green, float blue)
{
    unit->setSwatchColor(red, green, blue);
}

extern "C" void setMenuSelectColorCallbacks(SelectColorUnit *unit,
                                            Drawable::DrawCallback swatchCallback,
                                            Drawable::DrawCallback nameCallback)
    __asm__("setDrawCallbacks__Q29gt2k_menu15SelectColorUnitPFPQ29gt2k_menu8Drawable_vT1");
extern "C" void setMenuSelectColorCallbacks(SelectColorUnit *unit,
                                            Drawable::DrawCallback swatchCallback,
                                            Drawable::DrawCallback nameCallback)
{
    unit->setDrawCallbacks(swatchCallback, nameCallback);
}

extern "C" void stopMenuSelectColorUnit(SelectColorUnit *unit)
    __asm__("stop__Q29gt2k_menu15SelectColorUnit");
extern "C" void stopMenuSelectColorUnit(SelectColorUnit *unit)
{
    unit->stop();
}

extern "C" void startMenuSelectColorUnit(SelectColorUnit *unit,
                                         const MenuScriptCommand *swatchScript,
                                         const MenuScriptCommand *nameScript)
    __asm__("start__Q29gt2k_menu15SelectColorUnitPC17MenuScriptCommandT1");
extern "C" void startMenuSelectColorUnit(SelectColorUnit *unit,
                                         const MenuScriptCommand *swatchScript,
                                         const MenuScriptCommand *nameScript)
{
    unit->start(swatchScript, nameScript);
}

extern "C" void startMenuColorName(SelectColorUnit *unit, const MenuScriptCommand *script)
    __asm__("startName__Q29gt2k_menu15SelectColorUnitPC17MenuScriptCommand");
extern "C" void startMenuColorName(SelectColorUnit *unit, const MenuScriptCommand *script)
{
    unit->startName(script);
}

extern "C" void startMenuColorSwatch(SelectColorUnit *unit, const MenuScriptCommand *script)
    __asm__("startSwatch__Q29gt2k_menu15SelectColorUnitPC17MenuScriptCommand");
extern "C" void startMenuColorSwatch(SelectColorUnit *unit, const MenuScriptCommand *script)
{
    unit->startSwatch(script);
}

SelectColorUnit::SelectColorUnit(TexFile *texture, int image, SideRuler *ruler, int row,
                                 Object *parent) :
    Object(parent), swatch(0), name(texture, image, 0)
{
    this->ruler = ruler;
    this->row = row;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuSelectColorUnitTypeName[];
extern const char g_selectColorUnitRectangle1TypeName[];
extern const char g_selectColorUnitImage1TypeName[];
extern const char g_selectColorUnitTransitive1TypeName[];

extern "C" int *getMenuSelectColorUnitTypeInfo()
{
    if (!__tiQ29gt2k_menu15SelectColorUnit[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu15SelectColorUnit, g_menuSelectColorUnitTypeName,
                  (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu15SelectColorUnit;
}

extern "C" void destroyMenuSelectColorUnit(SelectColorUnit *unit, int flags)
    __asm__("_$_Q29gt2k_menu15SelectColorUnit");
extern "C" void destroyMenuSelectColorUnit(SelectColorUnit *unit, int flags)
{
    unit->SelectColorUnit::~SelectColorUnit();
    if (flags & 1)
        Object::operator delete(unit);
}

extern "C" void updateSelectColorUnitTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" int *getSelectColorUnitRectangle1TypeInfo()
{
    if (!g_menuRectangleTypeInfo[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(g_menuRectangleTypeInfo, g_selectColorUnitRectangle1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return g_menuRectangleTypeInfo;
}

extern "C" void destroySelectColorUnitRectangle1(Rectangle<1> *rectangle, int flags)
{
    typedef Rectangle<1> SingleTrackRectangle;
    rectangle->SingleTrackRectangle::~SingleTrackRectangle();
    if (flags & 1)
        Object::operator delete(rectangle);
}

extern "C" int *getSelectColorUnitImage1TypeInfo()
{
    if (!__tiQ29gt2k_menut5Image1i1[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menut5Image1i1, g_selectColorUnitImage1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menut5Image1i1;
}

extern "C" void destroySelectColorUnitImage1(Image<1> *image, int flags)
{
    typedef Image<1> SingleTrackImage;
    image->SingleTrackImage::~SingleTrackImage();
    if (flags & 1)
        Object::operator delete(image);
}

extern "C" int *getSelectColorUnitTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_selectColorUnitTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroySelectColorUnitTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
