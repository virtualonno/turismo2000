#ifndef MENU_RANGE_H
#define MENU_RANGE_H

namespace gt2k_menu {
/* A choice that the player steps through. */
struct MenuRange {
    enum Mode { WRAP, CLAMP };

    int index;
    int first, limit;
    Mode mode;                  /* at the ends */

    void setRange(int first, int limit)
    {
        this->first = first;
        this->limit = limit;
    }
    void setMode(Mode mode) { this->mode = mode; }
    void setIndex(int index) { this->index = index; }
    int getIndex() const { return index; }
    int step(int delta);        /* Returns whether the index changed. */
};

}

#endif
