/* The specifications of the cars, and the sine and cosine that the simulation looks up.
 * Section: .data (0x002910C8..0x00296948, 22656 bytes)
 */
#include "car_spec.h"

struct CarSpecsAndAngleTables {
    struct CarSpec raceCarSpecs[14];
    short sineTable[4096], cosineTable[4096];
};

struct CarSpecsAndAngleTables g_carSpecsAndAngleTables
    __attribute__((section(".data"), aligned(8))) = {
    {
        {
            .code = "m2g6n", .frontExtent = 2212, .rearExtent = 2174, .width = 1770,
            .height = 1415, .wheelbase = 2510, .frontWeight = 60, .minimumRpm = 60,
            .tracks = { 1504, 1504 }, .gearRatios = { 3416, 2785, 1950, 1407, 1031, 761, -1, -1 },
            .finalDriveRatio = 4529, .gearCount = 5, .engineInertia = 15, .engineBrakeTorque = 33,
            .boostLimit = 10, .brakeSlipGains = { 120, 120 }, .redlineRpm = 72, .maximumRpm = 77,
            .unused51 = 150,
            .torqueRpms = { 11, 16, 22, 27, 33, 38, 44, 49, 55, 60, 66, 71, 77, 255, 255, 255 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 1,
            .torquePointCount = 13, .yawInertia = 53, .pitchInertia = 90, .rollInertia = 43,
            .mass = 1360, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 30,
            .handbrakeStrength = 50, .wheelInertia = { 32, 32 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 22, 22 }, .tireAspects = { 9, 9 },
            .suspensions = {
                {
                    .springRate = 26, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 19, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 12, 25 },
            .driveLayout = LAYOUT_ALL_WHEEL_DRIVE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 150, 150 }, .steeringRate = 9, .frontTorque = 30,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1500, 1810, 2260, 3290, 3750, 3810, 3800, 3760, 3680, 3490, 3310, 3090, 2810,
                0xffff, 0xffff, 0xffff
            },
            .turbos = { { .rpm = 65, .peak = 10, .response = 70 }, { 0 } },
            .gripPercents = { 103, 100 }, .shaftInertia = { 12, 12 }, .differentials = "hy",
            .preloads = { 3, 30 }, .accelerationLocks = { 18, 0 }, .decelerationLocks = { 8, 0 },
            .damperPercents = { 90, 78 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1110, .highTorqueScale = 1000
        },
        {
            .code = "m2a5r", .frontExtent = 2166, .rearExtent = 2183, .width = 1770,
            .height = 1415, .wheelbase = 2510, .frontWeight = 55, .minimumRpm = 60,
            .tracks = { 1524, 1544 }, .gearRatios = { -1, -1, -1, -1, -1, -1, -1, -1 },
            .finalDriveRatio = 4875, .gearCount = 5, .engineInertia = 17, .engineBrakeTorque = 38,
            .boostLimit = 15, .brakeSlipGains = { 120, 120 }, .redlineRpm = 72, .maximumRpm = 77,
            .unused51 = 240,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 71, 77, 255, 255 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 4,
            .torquePointCount = 14, .yawInertia = 40, .pitchInertia = 90, .rollInertia = 32,
            .mass = 1030, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 116, 104 }, .drag = 30,
            .handbrakeStrength = 60, .wheelInertia = { 22, 22 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 22, 22 }, .tireAspects = { 9, 9 }, .cambers = { 20, 10 },
            .suspensions = {
                {
                    .springRate = 40, .antiRoll = 110, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 44, 70, 96 }, .rebound = { 30, 72, 70, 150 }
                },
                {
                    .springRate = 30, .antiRoll = 85, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 42, 70, 89 }, .rebound = { 30, 63, 70, 137 }
                }
            },
            .tireGrips = { 200, 200 }, .downforces = { 30, 49 },
            .driveLayout = LAYOUT_ALL_WHEEL_DRIVE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 156, 183, 198, 212, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 156, 183, 198, 212, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 15, 25, 70, 122, 255 },
                        .longitudinalGrips = { 0, 160, 200, 200, 200, 200 },
                        .lateralGrips = { 140, 122, 111, 101, 96, 108 }
                    },
                    {
                        .count = 6, .slips = { 0, 11, 25, 138, 170, 255 },
                        .longitudinalGrips = { 0, 156, 180, 180, 172, 120 },
                        .lateralGrips = { 172, 174, 171, 161, 152, 92 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 15, 49, 102, 190, 255 },
                        .longitudinalGrips = { 0, 164, 176, 180, 160, 108 },
                        .lateralGrips = { 108, 94, 79, 61, 80, 124 }
                    },
                    {
                        .count = 6, .slips = { 0, 19, 33, 118, 210, 255 },
                        .longitudinalGrips = { 0, 156, 180, 180, 180, 144 },
                        .lateralGrips = { 116, 90, 35, 21, 40, 104 }
                    }
                }
            },
            .rideHeights = { 150, 150 }, .steeringRate = 9, .frontTorque = 50,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 200, 240, 235, 198 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 200, 240, 235, 198 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                2170, 2780, 3460, 4220, 5190, 5726, 5817, 5802, 5620, 5420, 5140, 4800, 4430, 4020,
                0xffff, 0xffff
            },
            .turbos = { { .rpm = 60, .peak = 15, .response = 50 }, { 0 } },
            .gripPercents = { 103, 100 }, .shaftInertia = { 9, 9 }, .differentials = "mm",
            .preloads = { 15, 15 }, .accelerationLocks = { 40, 40 },
            .decelerationLocks = { 20, 20 }, .damperPercents = { 90, 78 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 145, 145 }, .gearsAdjustable = 1, .gearTopSpeed = 26,
            .lowTorqueScale = 100, .torqueScale = 500, .highTorqueScale = 1000
        },
        {
            .code = "t291n", .frontExtent = 2082, .rearExtent = 2330, .width = 1720,
            .height = 1410, .wheelbase = 2670, .frontWeight = 55, .minimumRpm = 60,
            .tracks = { 1420, 1488 },
            .gearRatios = { 3672, 3874, 2175, 1484, 1223, 1000, 869, -1 }, .finalDriveRatio = 4100,
            .gearCount = 6, .engineInertia = 16, .engineBrakeTorque = 30,
            .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85, .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 254,
            .torquePointCount = 16, .yawInertia = 52, .pitchInertia = 90, .rollInertia = 42,
            .mass = 1340, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 29,
            .handbrakeStrength = 50, .wheelInertia = { 30, 34 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 21, 21 }, .tireAspects = { 9, 9 },
            .suspensions = {
                {
                    .springRate = 22, .antiRoll = 50, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 19, .antiRoll = 35, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 12, 21 },
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 135, 135 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1290, 1480, 1650, 1780, 1860, 1900, 1950, 2070, 2130, 2170, 2180, 2200, 2090, 2000,
                1850, 1616
            },
            .gripPercents = { 100, 101 }, .shaftInertia = { 0, 16 }, .differentials = "fh",
            .preloads = { 0, 3 }, .accelerationLocks = { 0, 18 }, .decelerationLocks = { 0, 8 },
            .damperPercents = { 75, 75 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1250, .highTorqueScale = 1000
        },
        {
            .code = "t291n", .frontExtent = 2082, .rearExtent = 2330, .width = 1720,
            .height = 1410, .wheelbase = 2670, .frontWeight = 55, .minimumRpm = 60,
            .tracks = { 1420, 1488 },
            .gearRatios = { 3672, 3874, 2175, 1484, 1223, 1000, 869, -1 }, .finalDriveRatio = 4100,
            .gearCount = 6, .engineInertia = 16, .engineBrakeTorque = 30,
            .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85, .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 254,
            .torquePointCount = 16, .yawInertia = 52, .pitchInertia = 90, .rollInertia = 42,
            .mass = 1340, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 29,
            .handbrakeStrength = 50, .wheelInertia = { 30, 34 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 21, 21 }, .tireAspects = { 9, 9 },
            .suspensions = {
                {
                    .springRate = 22, .antiRoll = 50, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 19, .antiRoll = 35, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 12, 21 },
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 135, 135 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1290, 1480, 1650, 1780, 1860, 1900, 1950, 2070, 2130, 2170, 2180, 2200, 2090, 2000,
                1850, 1616
            },
            .gripPercents = { 100, 101 }, .shaftInertia = { 0, 16 }, .differentials = "fh",
            .preloads = { 0, 3 }, .accelerationLocks = { 0, 18 }, .decelerationLocks = { 0, 8 },
            .damperPercents = { 75, 75 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1250, .highTorqueScale = 1000
        },
        {
            .code = "s2lgn", .frontExtent = 2252, .rearExtent = 2333, .width = 1695,
            .height = 1405, .wheelbase = 2630, .frontWeight = 60, .minimumRpm = 60,
            .tracks = { 1474, 1444 }, .gearRatios = { 3333, 3166, 1882, 1296, 972, 738, -1, -1 },
            .finalDriveRatio = 4444, .gearCount = 5, .engineInertia = 16, .engineBrakeTorque = 32,
            .boostLimit = 5, .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85,
            .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 1,
            .torquePointCount = 16, .yawInertia = 55, .pitchInertia = 90, .rollInertia = 44,
            .mass = 1410, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 30,
            .handbrakeStrength = 50, .wheelInertia = { 32, 32 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 21, 21 }, .tireAspects = { 9, 9 },
            .suspensions = {
                {
                    .springRate = 28, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 23, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 12, 21 },
            .driveLayout = LAYOUT_ALL_WHEEL_DRIVE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 160, 160 }, .steeringRate = 9, .frontTorque = 30,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1800, 2263, 2690, 2750, 2770, 2860, 3170, 3370, 3470, 3410, 3230, 3090, 2790, 2279,
                1849, 1445
            },
            .turbos = { { .rpm = 65, .peak = 5, .response = 100 }, { 0 } },
            .gripPercents = { 100, 100 }, .shaftInertia = { 12, 12 }, .differentials = "nh",
            .preloads = { 0, 5 }, .accelerationLocks = { 0, 20 }, .decelerationLocks = { 0, 10 },
            .damperPercents = { 90, 90 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1040, .highTorqueScale = 1000
        },
        {
            .code = "s2lgn", .frontExtent = 2252, .rearExtent = 2333, .width = 1695,
            .height = 1405, .wheelbase = 2630, .frontWeight = 60, .minimumRpm = 60,
            .tracks = { 1474, 1444 }, .gearRatios = { 3333, 3166, 1882, 1296, 972, 738, -1, -1 },
            .finalDriveRatio = 4444, .gearCount = 5, .engineInertia = 16, .engineBrakeTorque = 32,
            .boostLimit = 5, .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85,
            .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 1,
            .torquePointCount = 16, .yawInertia = 55, .pitchInertia = 90, .rollInertia = 44,
            .mass = 1410, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 30,
            .handbrakeStrength = 50, .wheelInertia = { 32, 32 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 21, 21 }, .tireAspects = { 9, 9 },
            .suspensions = {
                {
                    .springRate = 28, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 23, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 12, 21 },
            .driveLayout = LAYOUT_ALL_WHEEL_DRIVE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 160, 160 }, .steeringRate = 9, .frontTorque = 30,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1800, 2263, 2690, 2750, 2770, 2860, 3170, 3370, 3470, 3410, 3230, 3090, 2790, 2279,
                1849, 1445
            },
            .turbos = { { .rpm = 65, .peak = 5, .response = 100 }, { 0 } },
            .gripPercents = { 100, 100 }, .shaftInertia = { 12, 12 }, .differentials = "nh",
            .preloads = { 0, 5 }, .accelerationLocks = { 0, 20 }, .decelerationLocks = { 0, 10 },
            .damperPercents = { 90, 90 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1040, .highTorqueScale = 1000
        },
        {
            .code = "a28sn", .frontExtent = 2030, .rearExtent = 2227, .width = 1760,
            .height = 1230, .wheelbase = 2425, .frontWeight = 50, .minimumRpm = 60,
            .tracks = { 1436, 1414 }, .gearRatios = { 3288, 3483, 2015, 1391, 1000, 762, -1, -1 },
            .finalDriveRatio = 4300, .gearCount = 5, .engineInertia = 15, .engineBrakeTorque = 32,
            .boostLimit = 10, .brakeSlipGains = { 120, 120 }, .redlineRpm = 75, .maximumRpm = 80,
            .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 255 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 254,
            .torquePointCount = 15, .yawInertia = 50, .pitchInertia = 90, .rollInertia = 40,
            .mass = 1280, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 31,
            .handbrakeStrength = 60, .wheelInertia = { 30, 34 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 23, 25 }, .tireAspects = { 9, 8 },
            .suspensions = {
                {
                    .springRate = 48, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 36, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 15, 25 },
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 135, 135 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1500, 2050, 2580, 2860, 3010, 3130, 3150, 3200, 3190, 3190, 3180, 3090, 2790, 2490,
                2100, 0xffff
            },
            .turbos = {
                { .rpm = 45, .peak = 2, .response = 130 },
                { .rpm = 65, .peak = 8, .response = 80 }
            },
            .gripPercents = { 100, 102 }, .shaftInertia = { 0, 16 }, .differentials = "fh",
            .preloads = { 0, 5 }, .accelerationLocks = { 0, 20 }, .decelerationLocks = { 0, 10 },
            .damperPercents = { 75, 75 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1040, .highTorqueScale = 1000
        },
        {
            .code = "a28sn", .frontExtent = 2030, .rearExtent = 2227, .width = 1760,
            .height = 1230, .wheelbase = 2425, .frontWeight = 50, .minimumRpm = 60,
            .tracks = { 1436, 1414 }, .gearRatios = { 3288, 3483, 2015, 1391, 1000, 762, -1, -1 },
            .finalDriveRatio = 4300, .gearCount = 5, .engineInertia = 15, .engineBrakeTorque = 32,
            .boostLimit = 10, .brakeSlipGains = { 120, 120 }, .redlineRpm = 75, .maximumRpm = 80,
            .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 255 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 254,
            .torquePointCount = 15, .yawInertia = 50, .pitchInertia = 90, .rollInertia = 40,
            .mass = 1280, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 31,
            .handbrakeStrength = 60, .wheelInertia = { 30, 34 }, .rimDiameters = { 17, 17 },
            .tireWidths = { 23, 25 }, .tireAspects = { 9, 8 },
            .suspensions = {
                {
                    .springRate = 48, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 36, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 15, 25 },
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 135, 135 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                1500, 2050, 2580, 2860, 3010, 3130, 3150, 3200, 3190, 3190, 3180, 3090, 2790, 2490,
                2100, 0xffff
            },
            .turbos = {
                { .rpm = 45, .peak = 2, .response = 130 },
                { .rpm = 65, .peak = 8, .response = 80 }
            },
            .gripPercents = { 100, 102 }, .shaftInertia = { 0, 16 }, .differentials = "fh",
            .preloads = { 0, 5 }, .accelerationLocks = { 0, 20 }, .decelerationLocks = { 0, 10 },
            .damperPercents = { 75, 75 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1040, .highTorqueScale = 1000
        },
        {
            .code = "n24vn", .frontExtent = 2300, .rearExtent = 2296, .width = 1785,
            .height = 1360, .wheelbase = 2665, .frontWeight = 56, .minimumRpm = 60,
            .tracks = { 1424, 1498 },
            .gearRatios = { 3280, 3827, 2360, 1685, 1312, 1000, 793, -1 }, .finalDriveRatio = 3545,
            .gearCount = 6, .engineInertia = 15, .engineBrakeTorque = 33, .boostLimit = 12,
            .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85, .unused51 = 150,
            .torqueRpms = { 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 255 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 3,
            .torquePointCount = 15, .yawInertia = 60, .pitchInertia = 90, .rollInertia = 48,
            .mass = 1560, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 35,
            .handbrakeStrength = 50, .wheelInertia = { 32, 32 }, .rimDiameters = { 18, 18 },
            .tireWidths = { 24, 24 }, .tireAspects = { 8, 8 },
            .suspensions = {
                {
                    .springRate = 40, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 50, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 15, 25 },
            .driveLayout = LAYOUT_ALL_WHEEL_DRIVE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 130, 130 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                2150, 2470, 2840, 3250, 3620, 3920, 3990, 3800, 3540, 3310, 3070, 2860, 2720, 2400,
                1952, 0xffff
            },
            .turbos = {
                { .rpm = 48, .peak = 2, .response = 130 },
                { .rpm = 68, .peak = 10, .response = 70 }
            },
            .gripPercents = { 100, 100 }, .shaftInertia = { 12, 12 }, .differentials = "nm",
            .preloads = { 0, 7 }, .accelerationLocks = { 0, 30 }, .decelerationLocks = { 0, 15 },
            .damperPercents = { 78, 78 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 70, 70 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1160, .highTorqueScale = 1000
        },
        {
            .code = "n24vn", .frontExtent = 2300, .rearExtent = 2296, .width = 1785,
            .height = 1360, .wheelbase = 2665, .frontWeight = 56, .minimumRpm = 60,
            .tracks = { 1424, 1498 },
            .gearRatios = { 3280, 3827, 2360, 1685, 1312, 1000, 793, -1 }, .finalDriveRatio = 3545,
            .gearCount = 6, .engineInertia = 15, .engineBrakeTorque = 33, .boostLimit = 12,
            .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85, .unused51 = 150,
            .torqueRpms = { 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 255 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 3,
            .torquePointCount = 15, .yawInertia = 60, .pitchInertia = 90, .rollInertia = 48,
            .mass = 1560, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 46, 34 }, .drag = 35,
            .handbrakeStrength = 50, .wheelInertia = { 32, 32 }, .rimDiameters = { 18, 18 },
            .tireWidths = { 24, 24 }, .tireAspects = { 8, 8 },
            .suspensions = {
                {
                    .springRate = 40, .antiRoll = 80, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 34, 70, 66 }, .rebound = { 30, 54, 70, 104 }
                },
                {
                    .springRate = 50, .antiRoll = 60, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 30, 70, 56 }, .rebound = { 30, 50, 70, 100 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 15, 25 },
            .driveLayout = LAYOUT_ALL_WHEEL_DRIVE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 130, 130 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                2150, 2470, 2840, 3250, 3620, 3920, 3990, 3800, 3540, 3310, 3070, 2860, 2720, 2400,
                1952, 0xffff
            },
            .turbos = {
                { .rpm = 48, .peak = 2, .response = 130 },
                { .rpm = 68, .peak = 10, .response = 70 }
            },
            .gripPercents = { 100, 100 }, .shaftInertia = { 12, 12 }, .differentials = "nm",
            .preloads = { 0, 7 }, .accelerationLocks = { 0, 30 }, .decelerationLocks = { 0, 15 },
            .damperPercents = { 78, 78 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 70, 70 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1160, .highTorqueScale = 1000
        },
        {
            .code = "hnsnn", .frontExtent = 2192, .rearExtent = 2228, .width = 1810,
            .height = 1160, .wheelbase = 2530, .frontWeight = 45, .minimumRpm = 60,
            .tracks = { 1504, 1504 }, .gearRatios = { 3186, 3066, 1956, 1428, 1125, 914, 717, -1 },
            .finalDriveRatio = 4062, .gearCount = 6, .engineInertia = 15, .engineBrakeTorque = 33,
            .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85, .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 254,
            .torquePointCount = 16, .yawInertia = 49, .pitchInertia = 90, .rollInertia = 40,
            .mass = 1270, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 51, 39 }, .drag = 32,
            .handbrakeStrength = 60, .wheelInertia = { 30, 34 }, .rimDiameters = { 17, 18 },
            .tireWidths = { 24, 28 }, .tireAspects = { 8, 7 },
            .suspensions = {
                {
                    .springRate = 65, .antiRoll = 80, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 35, 70, 71 }, .rebound = { 30, 57, 70, 111 }
                },
                {
                    .springRate = 50, .antiRoll = 60, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 32, 70, 61 }, .rebound = { 30, 52, 70, 106 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 15, 25 }, .driveLayout = LAYOUT_MID_ENGINE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 135, 135 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                2360, 2530, 2650, 2720, 2770, 2950, 3010, 2980, 3070, 3090, 3040, 3020, 2850, 2650,
                2400, 2066
            },
            .gripPercents = { 98, 100 }, .shaftInertia = { 0, 16 }, .differentials = "fm",
            .preloads = { 0, 7 }, .accelerationLocks = { 0, 30 }, .decelerationLocks = { 0, 15 },
            .damperPercents = { 75, 75 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1040, .highTorqueScale = 1000
        },
        {
            .code = "hnsnn", .frontExtent = 2192, .rearExtent = 2228, .width = 1810,
            .height = 1160, .wheelbase = 2530, .frontWeight = 45, .minimumRpm = 60,
            .tracks = { 1504, 1504 }, .gearRatios = { 3186, 3066, 1956, 1428, 1125, 914, 717, -1 },
            .finalDriveRatio = 4062, .gearCount = 6, .engineInertia = 15, .engineBrakeTorque = 33,
            .brakeSlipGains = { 120, 120 }, .redlineRpm = 80, .maximumRpm = 85, .unused51 = 150,
            .torqueRpms = { 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85 },
            .steeringPointCount = 6, .steeringSpeeds = { 0, 32, 80, 140, 202, 255 },
            .steeringAngles = { 255, 150, 78, 38, 22, 19 }, .centerDifferential = 254,
            .torquePointCount = 16, .yawInertia = 49, .pitchInertia = 90, .rollInertia = 40,
            .mass = 1270, .unused92 = 56, .idleRpm = 250, .steeringAngle = 45,
            .countersteeringAngle = 35, .brakeStrength = { 51, 39 }, .drag = 32,
            .handbrakeStrength = 60, .wheelInertia = { 30, 34 }, .rimDiameters = { 17, 18 },
            .tireWidths = { 24, 28 }, .tireAspects = { 8, 7 },
            .suspensions = {
                {
                    .springRate = 65, .antiRoll = 80, .bumpRate = 5, .unsprungMass = 40,
                    .bound = { 30, 35, 70, 71 }, .rebound = { 30, 57, 70, 111 }
                },
                {
                    .springRate = 50, .antiRoll = 60, .bumpRate = 6, .unsprungMass = 40,
                    .bound = { 30, 32, 70, 61 }, .rebound = { 30, 52, 70, 106 }
                }
            },
            .tireGrips = { 150, 150 }, .downforces = { 15, 25 }, .driveLayout = LAYOUT_MID_ENGINE,
            .slipAngleCurves = {
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                },
                {
                    .count = 8, .angles = { 0, 12, 18, 24, 32, 43, 133, 255 },
                    .grips = { 0, 164, 191, 206, 216, 221, 230, 230 }
                }
            },
            .slipRatioCurves = {
                {
                    {
                        .count = 6, .slips = { 0, 11, 45, 66, 126, 255 },
                        .longitudinalGrips = { 0, 188, 200, 196, 176, 120 },
                        .lateralGrips = { 200, 200, 200, 180, 144, 116 }
                    },
                    {
                        .count = 6, .slips = { 0, 14, 29, 86, 170, 255 },
                        .longitudinalGrips = { 0, 176, 200, 200, 124, 112 },
                        .lateralGrips = { 200, 200, 200, 200, 184, 124 }
                    }
                },
                {
                    {
                        .count = 6, .slips = { 0, 11, 37, 58, 82, 255 },
                        .longitudinalGrips = { 0, 168, 200, 200, 180, 140 },
                        .lateralGrips = { 200, 200, 200, 192, 164, 140 }
                    },
                    {
                        .count = 6, .slips = { 0, 13, 37, 86, 170, 255 },
                        .longitudinalGrips = { 0, 180, 200, 188, 100, 88 },
                        .lateralGrips = { 200, 200, 152, 128, 128, 128 }
                    }
                }
            },
            .rideHeights = { 135, 135 }, .steeringRate = 9, .frontTorque = 255,
            .loadCurves = {
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } },
                { .count = 4, .inputs = { 0, 52, 100, 200 }, .grips = { 188, 204, 231, 223 } }
            },
            .camberCurves = {
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } },
                { .count = 4, .inputs = { 0, 130, 164, 255 }, .grips = { 200, 172, 166, 148 } }
            },
            .torques = {
                2360, 2530, 2650, 2720, 2770, 2950, 3010, 2980, 3070, 3090, 3040, 3020, 2850, 2650,
                2400, 2066
            },
            .gripPercents = { 98, 100 }, .shaftInertia = { 0, 16 }, .differentials = "fm",
            .preloads = { 0, 7 }, .accelerationLocks = { 0, 30 }, .decelerationLocks = { 0, 15 },
            .damperPercents = { 75, 75 }, .toes = { 128, 128 },
            .surfaceGrips = { 100, 90, 60, 60, 60, 80, 80, 0 }, .bumpTravels = { 45, 45 },
            .reboundTravels = { 80, 80 }, .gearTopSpeed = 255, .lowTorqueScale = 100,
            .torqueScale = 1040, .highTorqueScale = 1000
        },
        { .code = "-null" },
        { .code = "-null" }
    },
    /* 4096 steps to a turn, 1.0 = 4096 */
    { 0 },
    { 0 }
};

__asm__(".globl g_raceCarSpecs\ng_raceCarSpecs = g_carSpecsAndAngleTables + 0\n");
__asm__(".globl g_sineTable\ng_sineTable = g_carSpecsAndAngleTables + 6272\n");
__asm__(".globl g_cosineTable\ng_cosineTable = g_carSpecsAndAngleTables + 14464\n");
