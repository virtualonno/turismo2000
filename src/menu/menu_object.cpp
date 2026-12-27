/* ObjectRoot maintains the hierarchical doubly linked menu-object tree and dispatches its update and draw phases. */
#pragma implementation "gt2k_menu.h"

#include "gt2k_menu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using gt2k_menu::Object;
using gt2k_menu::ObjectRoot;

void Object::insertAfter(Object *object)
{
    previous = object;
    next = object->next;
    if (object->next)
        object->next->previous = this;
    object->next = this;
    parent = object->parent;
    if (parent->last == previous)
        parent->last = this;
}

void Object::appendTo(Object *parent)
{
    Object *last = parent->last;

    if (last) {
        previous = last;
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
                parent->last = object->previous;
            if (object->previous)
                object->previous->next = object->next;
            if (object->next)
                object->next->previous = object->previous;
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

gt2k_menu::ObjectRoot g_menuObjectRoot __attribute__((aligned(8)));
