#ifndef MOUNT_CAMERA_H
#define MOUNT_CAMERA_H

/* A camera that is fixed to the car, for the camera shots of the course. The coordinates
   are those of the car model: x to the right, y upwards and z backwards. */
struct MountCamera {
    float x, y, z;
    float carYaw, carPitch, carRoll;    /* degrees, turns the camera around the car */
    float yaw, pitch, roll;             /* degrees, turns the view */
};

enum MountCameraIndex {
    MOUNT_DRIVER,
    MOUNT_LEFT = 8, MOUNT_RIGHT, MOUNT_LEFT_REAR, MOUNT_RIGHT_REAR,
    MOUNT_ABOVE,                        /* does not turn with the car */
    MOUNT_CAMERA_COUNT
};

#ifdef __cplusplus
extern "C" {
#endif

extern struct MountCamera g_mountCameras[MOUNT_CAMERA_COUNT];

#ifdef __cplusplus
}
#endif

#endif
