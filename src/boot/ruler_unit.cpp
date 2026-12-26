#include "literals.h"
#include "menu_type_info.h"
#include "menu_widgets.h"
#include "pgl.h"

using namespace gt2k_menu;

void RulerUnit::draw()
{
    y = ruler->getRowY(row, params[0]);
    if (selected) {
        float normalWidth = width;
        float normalHeight = height;
        width *= 1.5f;
        height *= 1.5f;
        Drawable::draw();
        width = normalWidth;
        height = normalHeight;
    } else {
        Drawable::draw();
    }
    openMenuScissor(g_litMenuWidthOfRuler, 100.0f);
}

/* The compiler's copies of the inherited function, which nothing uses, and of the inline
   members. */

extern "C" void updateRulerUnitTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" void deselectMenuRulerUnit(RulerUnit *unit) __asm__("deselect__Q29gt2k_menu9RulerUnit");
extern "C" void deselectMenuRulerUnit(RulerUnit *unit)
{
    unit->deselect();
}

extern "C" void selectMenuRulerUnit(RulerUnit *unit) __asm__("select__Q29gt2k_menu9RulerUnit");
extern "C" void selectMenuRulerUnit(RulerUnit *unit)
{
    unit->select();
}

RulerUnit::RulerUnit(TexFile *texture, int image, SideRuler *ruler, int row, Object *parent) :
    Image<1>(texture, image, parent)
{
    this->ruler = ruler;
    this->row = row;
    selected = 0;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuRulerUnitTypeName[];
extern const char g_rulerUnitImage1TypeName[];
extern const char g_rulerUnitTransitive1TypeName[];

extern "C" int *getMenuRulerUnitTypeInfo()
{
    if (!__tiQ29gt2k_menu9RulerUnit[0]) {
        getMenuImage1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu9RulerUnit, g_menuRulerUnitTypeName, (const std::type_info *)__tiQ29gt2k_menut5Image1i1);
    }
    return __tiQ29gt2k_menu9RulerUnit;
}

extern "C" void destroyMenuRulerUnit(RulerUnit *unit, int flags)
    __asm__("_$_Q29gt2k_menu9RulerUnit");
extern "C" void destroyMenuRulerUnit(RulerUnit *unit, int flags)
{
    unit->RulerUnit::~RulerUnit();
    if (flags & 1)
        Object::operator delete(unit);
}

extern "C" int *getRulerUnitImage1TypeInfo()
{
    if (!__tiQ29gt2k_menut5Image1i1[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menut5Image1i1, g_rulerUnitImage1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menut5Image1i1;
}

extern "C" int *getRulerUnitTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_rulerUnitTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroyRulerUnitTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
