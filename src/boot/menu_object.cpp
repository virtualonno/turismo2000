#include "gt2k_menu.h"
#include "menu_type_info.h"

using gt2k_menu::Object;
using gt2k_menu::ObjectRoot;

void Object::insertAfter(Object *object)
{
    prev = object;
    next = object->next;
    if (object->next)
        object->next->prev = this;
    object->next = this;
    parent = object->parent;
    if (parent->last == prev)
        parent->last = this;
}

void Object::appendTo(Object *parent)
{
    Object *last = parent->last;

    if (last) {
        prev = last;
        next = 0;
        last->next = this;
    } else {
        parent->first = this;
    }
    parent->last = this;
    this->parent = parent;
}

ObjectRoot::~ObjectRoot()
{
    deleteChildren();
}

void ObjectRoot::deleteTree(Object *object)
{
    if (object->next)
        deleteTree(object->next);
    if (object->first)
        deleteTree(object->first);
    delete object;
}

void ObjectRoot::deleteChildren()
{
    if (first)
        deleteTree(first);
}

void ObjectRoot::update()
{
    if (first)
        updateList(this, first);
}

void ObjectRoot::updateList(Object *parent, Object *object)
{
    do {
        Object *next;
        if (object->state == DEAD) {
            if (object == parent->first)
                parent->first = object->next;
            if (object == parent->last)
                parent->last = object->prev;
            if (object->prev)
                object->prev->next = object->next;
            if (object->next)
                object->next->prev = object->prev;
            next = object->next;
            delete object;
        } else {
            if (object->state == ACTIVE) {
                object->update();
            } else {
                if (object->notifyOnRemove)
                    object->onRemove();
                for (Object *child = object->first; child; child = child->next)
                    child->state = FINISHING;
                object->state = DEAD;
            }
            if (object->first)
                updateList(object, object->first);
            next = object->next;
        }
        object = next;
    } while (object);
}

void ObjectRoot::draw()
{
    if (first)
        drawList(first);
}

void ObjectRoot::drawList(Object *object)
{
    do {
        if (object->state == ACTIVE)
            object->draw();
        if (object->first)
            drawList(object->first);
        if (object->state == ACTIVE)
            object->afterDraw();
        object = object->next;
    } while (object);
}

void ObjectRoot::drawBackLayer()
{
    if (first)
        drawLayer(first, 0);
}

void ObjectRoot::drawFrontLayer()
{
    if (first)
        drawLayer(first, 1);
}

void ObjectRoot::drawLayer(Object *object, int layer)
{
    do {
        if (object->state == ACTIVE && object->layer == layer)
            object->draw();
        if (object->first)
            drawLayer(object->first, layer);
        if (object->state == ACTIVE && object->layer == layer)
            object->afterDraw();
        object = object->next;
    } while (object);
}

void ObjectRoot::clear()
{
    deleteChildren();
}

Object::~Object()
{
}

void Object::update()
{
}

void Object::draw()
{
}

void Object::afterDraw()
{
}

void Object::onRemove()
{
}

extern "C" void destroyMenuObjectRootInstance()
{
    g_menuObjectRoot.ObjectRoot::~ObjectRoot();
}

extern "C" void constructMenuObjectRootInstance()
{
    ::new (&g_menuObjectRoot) ObjectRoot;
}

/* The compiler's copies of the inline members. */

extern "C" ObjectRoot *constructMenuObjectRoot(ObjectRoot *root)
    __asm__("__Q29gt2k_menu10ObjectRoot");
extern "C" ObjectRoot *constructMenuObjectRoot(ObjectRoot *root)
{
    return ::new (root) ObjectRoot;
}

extern const char g_menuObjectRootTypeName[];

extern "C" int *getMenuObjectRootTypeInfo()
{
    if (!__tiQ29gt2k_menu10ObjectRoot[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu10ObjectRoot, g_menuObjectRootTypeName, (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu10ObjectRoot;
}

extern "C" void freeMenuObject(void *object) __asm__("__dl__Q29gt2k_menu6ObjectPv");
extern "C" void freeMenuObject(void *object)
{
    Object::operator delete(object);
}

extern "C" void *allocateMenuObject(__SIZE_TYPE__ size) __asm__("__nw__Q29gt2k_menu6ObjectUi");
extern "C" void *allocateMenuObject(__SIZE_TYPE__ size)
{
    return Object::operator new(size);
}

extern "C" void clearMenuObjectRemoveNotice(Object *object)
    __asm__("clearRemoveNotice__Q29gt2k_menu6Object");
extern "C" void clearMenuObjectRemoveNotice(Object *object)
{
    object->clearRemoveNotice();
}

extern "C" int isMenuObjectActive(Object *object) __asm__("isActive__Q29gt2k_menu6Object");
extern "C" int isMenuObjectActive(Object *object)
{
    return object->isActive();
}

extern "C" Object::State getMenuObjectState(Object *object)
    __asm__("getState__Q29gt2k_menu6Object");
extern "C" Object::State getMenuObjectState(Object *object)
{
    return object->getState();
}

extern "C" void finishMenuObject(Object *object) __asm__("finish__Q29gt2k_menu6Object");
extern "C" void finishMenuObject(Object *object)
{
    object->finish();
}

extern "C" Object *getMenuObjectParent(Object *object) __asm__("getParent__Q29gt2k_menu6Object");
extern "C" Object *getMenuObjectParent(Object *object)
{
    return object->getParent();
}

/* The class has three constructors with an argument. Two of them do the same. */

extern "C" Object *constructMenuObjectAfter(Object *object, Object *after)
{
    ::new (object) Object;
    if (after)
        object->insertAfter(after);
    return object;
}

extern "C" Object *constructMenuObjectBelow(Object *object, Object *parent)
{
    return ::new (object) Object(parent);
}

extern "C" Object *constructMenuObject(Object *object, Object *parent)
    __asm__("__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object");
extern "C" Object *constructMenuObject(Object *object, Object *parent)
{
    return ::new (object) Object(parent);
}

extern "C" void resetMenuObject(Object *object) __asm__("reset__Q29gt2k_menu6Object");
extern "C" void resetMenuObject(Object *object)
{
    object->reset();
}

extern "C" void moveMenuObjectToBackLayer(Object *object)
    __asm__("moveToBackLayer__Q29gt2k_menu6Object");
extern "C" void moveMenuObjectToBackLayer(Object *object)
{
    object->moveToBackLayer();
}

extern "C" void moveMenuObjectToFrontLayer(Object *object)
    __asm__("moveToFrontLayer__Q29gt2k_menu6Object");
extern "C" void moveMenuObjectToFrontLayer(Object *object)
{
    object->moveToFrontLayer();
}

extern "C" int *getMenuObjectTypeInfo()
{
    if (!__tiQ29gt2k_menu6Object[0])
        __rtti_user(__tiQ29gt2k_menu6Object, "Q29gt2k_menu6Object");
    return __tiQ29gt2k_menu6Object;
}
