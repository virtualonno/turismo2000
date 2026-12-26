#ifndef CONTROL_H
#define CONTROL_H

/* Game controllers. A PSPort reads one controller; a Control is what a part of the
   game sees of it. The manager updates all attached controls once a frame. */

class Control;

class ControlDevicePort {
public:
    virtual void read(Control *control) = 0;
};

enum {
    CONTROL_DISCONNECTED = 0,
    CONTROL_CONNECTED = 1
};

enum { /* kinds of controller, the upper half of the byte that identifies it */
    CONTROL_NEGCON = 2,
    CONTROL_DIGITAL = 4,
    CONTROL_JOYSTICK = 5,
    CONTROL_ANALOG = 7,
    CONTROL_PRESSURE = 9        /* buttons report how hard they are pressed */
};

enum {
    BUTTON_L2 = 0x0001,
    BUTTON_R2 = 0x0002,
    BUTTON_L1 = 0x0004,
    BUTTON_R1 = 0x0008,
    BUTTON_TRIANGLE = 0x0010,
    BUTTON_CIRCLE = 0x0020,
    BUTTON_CROSS = 0x0040,
    BUTTON_SQUARE = 0x0080,
    BUTTON_SELECT = 0x0100,
    BUTTON_START = 0x0800,
    BUTTON_UP = 0x1000,
    BUTTON_RIGHT = 0x2000,
    BUTTON_DOWN = 0x4000,
    BUTTON_LEFT = 0x8000
};

enum { /* Control::analog */
    ANALOG_RIGHT_STICK_X, ANALOG_RIGHT_STICK_Y, ANALOG_LEFT_STICK_X, ANALOG_LEFT_STICK_Y,
    ANALOG_RIGHT, ANALOG_LEFT, ANALOG_UP, ANALOG_DOWN,
    ANALOG_TRIANGLE, ANALOG_CIRCLE, ANALOG_CROSS, ANALOG_SQUARE,
    ANALOG_L1, ANALOG_R1, ANALOG_L2, ANALOG_R2,
    ANALOG_COUNT
};

class ControlManagerClass {
public:
    class PSPort : public ControlDevicePort {
    public:
        int open();
        void update();
        virtual void read(Control *control);
        void clearMotors();

        enum { MOTOR_COUNT = 6 };

        signed char port, slot;
        unsigned char id, pressure;
        int state, type, mode;
        unsigned char report[32];       /* as scePadRead returns it */
        signed char actuatorCount;      /* -1 until the motors are assigned */
        unsigned char motors[MOTOR_COUNT];
        unsigned char alignment[MOTOR_COUNT];
    };

    enum { SLOTS_PER_PORT = 4, SLOT_COUNT = 8 };

    void initialize();
    void shutdown();
    void update();
    void attach(Control *control, unsigned int slot);
    void detach(Control *control);
    void clearControls();
    int getSlotState(unsigned int slot);

    PSPort slots[SLOT_COUNT];
    Control *first;
};

class Control {
public:
    virtual void update();
    virtual ~Control();
    virtual int getHeldButtons();
    virtual int getPressedButtons();
    virtual int getReleasedButtons();
    virtual int getAnalog(unsigned int index);

    int getActuatorCount();
    void setMotor(int index, int strength);
    void stopMotors();
    int getState();
    int getAnalogByte(unsigned int index);
    int getPreviousButtons();
    int getButtons();
    int getMode();
    int getType();

    Control *previous, *next;
    ControlManagerClass::PSPort *source;
    int state, type, mode;
    unsigned int buttons, previousButtons;
    unsigned char analog[ANALOG_COUNT];
};

extern ControlManagerClass g_controllerManager;
extern Control g_idleControl;       /* never attached, so that no button is ever pressed */
/* Both ends and the middle of the stick's range are flat. */
extern const unsigned char g_stickResponse[256];

#endif
