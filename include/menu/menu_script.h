#ifndef MENU_SCRIPT_H
#define MENU_SCRIPT_H

/* The scripts that move, scale and colour the objects of the menu. A script is an array of
   commands. Times are in seconds, speeds are per second, and colours go from 0 to 1. Positions
   count from the middle of the screen to the right and down. */

/* The size of the screen in the units of the menu, and its upper left corner. */
#define MENU_WIDTH 142.857147f
#define MENU_HEIGHT 100.0f
#define MENU_LEFT (-MENU_WIDTH / 2.0f)
#define MENU_TOP (-MENU_HEIGHT / 2.0f)

#ifdef __cplusplus
namespace gt2k_menu { class Object; }
typedef gt2k_menu::Object MenuScriptObject;
#else
typedef void MenuScriptObject;
#endif

enum MenuScriptOpcode {                 /* arguments; values */
    MENU_SCRIPT_NEXT,
    MENU_SCRIPT_JUMP,                   /* distance, 0 stays at this command */
    MENU_SCRIPT_REPEAT,                 /* distance, how often */
    MENU_SCRIPT_RESTART,
    MENU_SCRIPT_WAIT,                   /* ; time */
    MENU_SCRIPT_FINISH,
    MENU_SCRIPT_SET_RECT,               /* ; x, y, width, height */
    MENU_SCRIPT_MOVE_BY,                /* ; speed x, speed y, time */
    MENU_SCRIPT_MOVE_TO,                /* ; x, y, speed */
    MENU_SCRIPT_SCALE_BY,               /* ; speed of the width, of the height, time */
    MENU_SCRIPT_SCALE_TO,               /* ; width, height, speed */
    MENU_SCRIPT_SKIP,
    MENU_SCRIPT_SET_COLOR,              /* ; red, green, blue, alpha */
    MENU_SCRIPT_SET_VERTEX_COLOR,       /* corner; red, green, blue, alpha */
    MENU_SCRIPT_STEP_COLOR,             /* ; four speeds, time */
    MENU_SCRIPT_STEP_VERTEX_COLORS,     /* two corners; four speeds, time */
    MENU_SCRIPT_FADE_TO_COLOR,          /* ; red, green, blue, alpha, time */
    MENU_SCRIPT_SET_SHRINK,             /* ; x, y */
    MENU_SCRIPT_STEP_SHRINK,            /* ; speed x, speed y, time */
    MENU_SCRIPT_SET_STEP,               /* ; x, y */
    MENU_SCRIPT_STEP_STEP,              /* ; speed x, speed y, time */
    MENU_SCRIPT_SET_PARAMS,             /* ; four values */
    MENU_SCRIPT_STEP_PARAMS,            /* ; four speeds, time */
    MENU_SCRIPT_CALL                    /* callback */
};

struct MenuScriptCommand {
    int opcode;
    union {
        int numbers[3];
        void (*callback)(MenuScriptObject *object);     /* gets the object with the script */
    } args;
    float values[7];
    int yield;                          /* the next command waits for the next frame */
};

#endif
