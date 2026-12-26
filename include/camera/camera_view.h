#ifndef CAMERA_VIEW_H
#define CAMERA_VIEW_H

/* How a camera shows a car. */
enum CameraViewKind {
    VIEW_FROM_CAR,      /* out of the car, which is not drawn itself */
    VIEW_BEHIND_CAR,
    VIEW_OUTSIDE        /* also every car but the one the camera follows */
};

#endif
