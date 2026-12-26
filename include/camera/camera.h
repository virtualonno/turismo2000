#ifndef CAMERA_H
#define CAMERA_H

#ifdef __cplusplus

#include "camera_view.h"
#include "control.h"

class CameraSwitcher;
class RaceEntryCar;
class RaceInput;
class RaceContext;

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

#endif

#endif
