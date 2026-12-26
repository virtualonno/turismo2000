#ifndef CAMERA_H
#define CAMERA_H

#ifdef __cplusplus

#pragma interface

class CameraSwitcher;
class Control;
class RaceEntryCar;
class RaceInput;
class RaceContext;

/* How a camera shows a car. */
enum CameraViewKind {
    VIEW_FROM_CAR,      /* out of the car, which is not drawn itself */
    VIEW_BEHIND_CAR,
    VIEW_OUTSIDE        /* also every car but the one the camera follows */
};

class CameraBase {
public:
    virtual ~CameraBase();
    virtual void applyProjection();
    virtual void applyView();
    virtual void update(Control *control);
};

/* A camera of the race. It remembers where the eye was in the last frame. */
class RaceCameraBase : public CameraBase {
public:
    struct Position {
        float x, y, z, w;
    } __attribute__((aligned(8)));

    struct Matrix {
        float m[16];
    } __attribute__((aligned(8)));

    RaceCameraBase();
    virtual ~RaceCameraBase();
    void updateView(Control *control);
    virtual int updateMatrix(Control *control);     /* 0 if the view jumped */
    virtual int getViewKind();
    virtual int getFlags();
    virtual void setProjection(float left, float right, float bottom, float top,
                               float nearPlane, float farPlane, float distance);
    virtual void applyView();
    virtual RaceEntryCar *getCar();
    float getPreviousEyeZ();
    float getPreviousEyeY();
    float getPreviousEyeX();
    float getEyeZ();
    float getEyeY();
    float getEyeX();
    int getContinuous();
    void setContinuous(int continuous);
    RaceEntryCar *getTarget();
    void setTarget(RaceEntryCar *car);

    Matrix matrix __attribute__((aligned(64)));
    Position eye, previousEye;
    RaceEntryCar *car;
    int continuous;             /* no cut since the last frame */
};

/* The camera on a car: at the driver's eyes or behind the car. */
class AutomobileCamera : public RaceCameraBase {
public:
    enum { VIEW_COUNT = 2 };

    AutomobileCamera();
    virtual ~AutomobileCamera();
    void applyTransform();
    virtual int updateMatrix(Control *control);
    virtual int getViewKind();
    virtual void setProjection(float left, float right, float bottom, float top,
                               float nearPlane, float farPlane, float distance);

    int view;
    int lookBack;
};

/* The camera beside the course, which moves as the camera shots of the course say. */
class CourseCamera : public RaceCameraBase {
public:
    CourseCamera();
    virtual ~CourseCamera();
    virtual int updateMatrix(Control *control);
    virtual int getViewKind();
    virtual int getFlags();
    virtual void setProjection(float left, float right, float bottom, float top,
                               float nearPlane, float farPlane, float distance);
    void setFlags(int flags);
    void setViewKind(int kind);
    void setShot(int shot);
    void storeMatrix();
    void setZoom(float zoom);

    Matrix pendingMatrix;       /* taken over by the next update, like the shot */
    float zoom;
    int shot, pendingShot;
    int viewKind;
    int flags;                  /* of the shot */
};

/* The view of the race: the camera on the car in focus or the one beside the course. */
class CameraSwitcher : public CameraBase {
public:
    CameraSwitcher();
    virtual ~CameraSwitcher();
    virtual void update(RaceContext *race, RaceInput *input);
    virtual void applyProjection();
    virtual void applyView();
    int getViewKind();
    int getCarViewKind(RaceEntryCar *car);
    float getPreviousEyeZ();
    float getPreviousEyeY();
    float getPreviousEyeX();
    float getEyeZ();
    float getEyeY();
    float getEyeX();
    int getContinuous();
    int getFlags();
    int isFocusCar(RaceEntryCar *car);
    RaceCameraBase *getActiveCamera();
    void setActiveCamera(RaceCameraBase *camera);
    RaceEntryCar *getFocusCar();
    void setFocusCar(RaceEntryCar *car);

    float left, right, bottom, top, nearPlane, farPlane, distance;
    int state;                          /* 1 after the first update beside the course */
    RaceEntryCar *focusCar;
    RaceCameraBase *activeCamera;
};

/* A camera with a frustum, a position and angles in degrees. */
class SimpleCameraBase : public CameraBase {
public:
    void setPosition(float x, float y, float z)
    {
        this->x = x;
        this->y = y;
        this->z = z;
    }
    void setAngles(float pitch, float yaw, float roll)
    {
        this->pitch = pitch;
        this->yaw = yaw;
        this->roll = roll;
    }
    void setOffset(float x, float y)
    {
        offsetX = x;
        offsetY = y;
    }
    void setFrustum(float left, float right, float bottom, float top,
                    float nearPlane, float farPlane)
    {
        setFrustum(left, right, bottom, top, nearPlane, farPlane, nearPlane);
    }
    void setNearPlane(float nearPlane) { this->nearPlane = nearPlane; }
    void setFarPlane(float farPlane) { this->farPlane = farPlane; }
    float getNearPlane() { return nearPlane; }
    float getFarPlane() { return farPlane; }
    void print();
    virtual void update(Control *control);          /* keeps the angles within half a turn */
    virtual void applyProjection();
    void setFrustum(float left, float right, float bottom, float top,
                    float nearPlane, float farPlane, float distance);

    float offsetX, offsetY;
    float x, y, z;
    float pitch, yaw, roll;
    float left, right, bottom, top, nearPlane, farPlane, distance;
};

/* The compiler's copy of the inline destructor. */
extern "C" void destroyCameraBase(CameraBase *camera, int flags) __asm__("_$_10CameraBase");

/* Circles the car in the menus: z is the distance from it, pitch the height. */
class MenuCarCamera : public SimpleCameraBase {
public:
    MenuCarCamera() { spin = 0.0f; }
    void setSpin(float spin) { this->spin = spin; }
    virtual void update(Control *control);
    virtual void applyView();

    float spin;                 /* degrees per frame */
};

/* Looks at the surroundings that a car reflects. */
class DynamicEnvmapCamera : public CameraBase {
public:
    DynamicEnvmapCamera();
    void place(CameraSwitcher *view);
    virtual void applyView();

    float matrix[16] __attribute__((aligned(16)));
    float angle, height;
};

#else

/* Shared camera virtual methods referenced across C vtable data units. */
extern char applyView__10CameraBase[];
extern char applyView__14RaceCameraBase[];
extern char getFlags__14RaceCameraBase[];
extern char getCar__14RaceCameraBase[];
extern char applyProjection__16SimpleCameraBase[];

#endif

#endif
