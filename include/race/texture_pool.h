#ifndef TEXTURE_POOL_H
#define TEXTURE_POOL_H

struct TexFile;

/* The tire smoke of the race: up to 256 sprites that rise, grow, turn and fade. */
class UTexPool {
public:
    UTexPool();
    ~UTexPool();
    void reset();
    void load(int);

    /* DIRECTION 1 turns to positive angles, 0 to negative ones. Faint smoke is left out. */
    void add(int direction, float x, float y, float z, float opacity);
    void update();
    void draw();

private:
    enum {
        ENTRY_COUNT = 256,
        VARIANT_MASK = 7,           /* selects the opacity and how fast it turns */
        POSITIVE_ANGLES = 32
    };

    struct Entry {
        short next;
        int color;
        short flags;
        float scale, opacity, angle;
        float x, y, z;
    };

    Entry entries[ENTRY_COUNT];
    short activeHead, freeHead;     /* -1 ends a list */
    short addCount;
    TexFile *texture;
};

#endif
