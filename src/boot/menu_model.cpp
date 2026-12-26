#include "menu_showroom.h"
#include "menu_type_info.h"
#include "menu_widgets.h"

using namespace gt2k_menu;

void Model::update()
{
    Transitive<1>::update();
    g_menuShowroom.updateCamera();
}

void Model::draw()
{
    g_menuShowroom.setBlendColor(colors[0].red, colors[0].green, colors[0].blue, colors[0].alpha);
    if (params[0] > 0.0f || params[1] > 0.0f)
        g_menuShowroom.setBlur(params[0], params[1]);
    else
        g_menuShowroom.blurSamples = 1;
    if (params[2] > 0.0f)
        g_menuShowroom.mirrored = 1;
    else
        g_menuShowroom.mirrored = 0;
    g_menuShowroom.draw();
}

Model::Model(int number, Object *parent) : Transitive<1>(parent)
{
    this->number = number;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuModelTypeName[];
extern const char g_menuModelTransitive1TypeName[];

extern "C" int *getMenuModelTypeInfo()
{
    if (!__tiQ29gt2k_menu5Model[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu5Model, g_menuModelTypeName, (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menu5Model;
}

extern "C" void destroyMenuModel(Model *model, int flags) __asm__("_$_Q29gt2k_menu5Model");
extern "C" void destroyMenuModel(Model *model, int flags)
{
    model->Model::~Model();
    if (flags & 1)
        Object::operator delete(model);
}

extern "C" int *getMenuModelTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_menuModelTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void updateMenuModelTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" void destroyMenuModelTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
