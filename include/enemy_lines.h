#ifndef ENEMY_LINES_H
#define ENEMY_LINES_H

struct CarState;
struct RaceSimulation;
class RaceCourse;

/* The lines for the cars of the computer, from the course's .ene file. The kinds have the
   names of g_courseLineNames. */

enum EnemyLineKind {
    LINE_STANDARD,
    LINE_RIGHT, LINE_LEFT,          /* for passing */
    LINE_PIT_IN, LINE_PIT_STOP,
    LINE_EMERGENCY,                 /* only tells which of the passing lines is the inner one */
    LINE_ATTACK,
    LINE_KINDS,
    LINE_NONE = -1
};

/* The way from a point to the next one. */
enum EnemyLineSegment { SEGMENT_STRAIGHT, SEGMENT_LEFT_CURVE, SEGMENT_RIGHT_CURVE };

/* The coordinates are those of the cars, with 12 fraction bits. */
struct EnemyLinePoint {
    union {
        int curve;                  /* EnemyLineSegment */
        unsigned char segment;
    };
    int x, y, z;
    short section;                  /* of the course */
    signed char surface;
    unsigned char material;
    int distance;                   /* from the start line, 16 fraction bits */
    int radius;                     /* of the curve, negative to the right */
    int pitch, roll, heading;
};

struct EnemyLine {
    int pointCount;
    EnemyLinePoint points[1];
};

struct EnemyLines {
    int version;                    /* negative once the file is converted */
    int lineCount;
    EnemyLine *lines[LINE_KINDS];
};

extern "C" {
/* enemy_line.cpp */
int initializeEnemyLines(RaceSimulation *race, EnemyLines *lines);
int computeCourseLinePlacement(RaceSimulation *race, int *section, int *x, int *y, int *height,
                               int *heading, int offset);

/* ai_line_control.cpp */
int interpolateCourseLinePosition(RaceSimulation *race, int kind, int start, int distance,
                                  int *outX, int *outY);
}

/* The wanted line or the best one in its place, LINE_NONE without one. */
int selectAvailableCourseLine(const RaceSimulation *race, unsigned int line);

extern const char *g_courseLineNames[LINE_KINDS];
extern const unsigned char g_courseLineInitializationOrder[LINE_KINDS];
extern signed char g_courseLineFallbackOrder[LINE_KINDS][5];

#endif
