#include "car_setup.h"

/* Computes Q12 tyre section width, sidewall height, and wheel radius for one axle. */
short calculateTireDimensions(const CarSpec *spec, int axle, short *radius, short *width,
                              short *height)
{
    int rim, section, aspect;
    if (!axle) {
        section = spec->tireWidths[0];
        aspect = spec->tireAspects[0];
        rim = spec->rimDiameters[0];
    } else {
        section = spec->tireWidths[1];
        aspect = spec->tireAspects[1];
        rim = spec->rimDiameters[1];
    }
    *width = ((section * 10 + 5) << 12) / 1000;
    int rimRadius = rim * 254 * 4096 / 20000;
    *height = *width * aspect / 20;
    return *radius = *height + rimRadius;
}

/* Resolves DriveType, driven axle, Q12 front torque split, and coupling limit from CarSpec. */
int resolveDrivetrainSettings(const CarSpec *spec, unsigned char *driveType,
                              unsigned char *drivenAxle, short *torqueSplit, short *couplingLimit)
{
    *torqueSplit = 0;
    *couplingLimit = 0;
    switch (spec->driveLayout) {
    case LAYOUT_FRONT_ENGINE:
    case LAYOUT_MID_ENGINE:
    case LAYOUT_REAR_ENGINE:
        *driveType = DRIVE_REAR;
        *drivenAxle = 1;
        break;
    case LAYOUT_FRONT_DRIVE:
        *driveType = DRIVE_FRONT;
        *drivenAxle = 0;
        break;
    case LAYOUT_ALL_WHEEL_DRIVE: {
        int centerDifferential = spec->centerDifferential;
        *torqueSplit = (spec->frontTorque << 12) / 100;
        *drivenAxle = 1;
        switch (centerDifferential) {
        case 0:
            *driveType = DRIVE_FRONT_VISCOUS;
            *drivenAxle = 0;
            break;
        case 1:
            *driveType = DRIVE_ALL;
            break;
        case 2:
            *driveType = DRIVE_REAR_CLUTCH;
            if (spec->frontTorque >= 50)
                *torqueSplit = 4096;
            *couplingLimit = KGF(80);
            break;
        case 3:
            *driveType = DRIVE_REAR_CONTROLLED;
            /* Grows with the difference in speed between the axles. */
            *torqueSplit = fixedDivQ12(*torqueSplit, 10 * KMH);
            *couplingLimit = KGF(150);
            break;
        case 4:
            *driveType = DRIVE_ALL_LOCKING;
            break;
        }
        break;
    }
    }
    return *driveType;
}
