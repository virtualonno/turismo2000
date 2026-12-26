#ifndef LITERALS_H
#define LITERALS_H

/* Shared float constants placed in .lit4 data units so each keeps its own symbol.
 * Volatile scalars and the two-float g_litGearRed array preserve load order across calls. */

/* src/data/menu_tick.c, ruler_scale.c and menu_floats.c */
extern const float g_litSecondsPerFrame;                    /* 1.0f / 60.0f */
extern const float g_litMenuWidthOfRuler;
extern const float g_litMenuWidthCopy1;
extern const float g_litMenuWidthCopy2;
extern const float g_litMenuLeft;

/* src/data/race_floats.c */
extern const float g_litSoundTravelPerFrame;                /* 5.524167f, in metres */
extern const volatile float g_litOffRoadPitchScale;         /* 19.2f */
extern const float g_litFullVolume;                         /* 16383.0f */
extern const float g_litNearestSoundDistance;               /* 0.01f */

/* src/data/texture_floats.c and background_floats.c */
extern const float g_litLowestSmokeOpacity;                 /* 0.498f */
extern const float g_litSmokeStartScale;                    /* 0.1f */
extern const float g_litBackgroundFrustumLeft;              /* -0.866025f */
extern const float g_litBackgroundFrustumRight;             /* 0.866025f */

/* src/data/hud_floats.c */
extern const float g_litSpeedRed;                           /* 0.9f */
extern const float g_litSpeedGreen;                         /* 0.6f */
extern const float g_litSpeedBlue;                          /* 0.2f */
extern const float g_litGearRed;                            /* 0.9f */
extern const float g_litGearGreen;                          /* 0.6f */
extern const volatile float g_litGearBlue;                  /* 0.2f */
extern const float g_litDimGearRed;                         /* 0.45f */
extern const float g_litDimGearGreen;                       /* 0.3f */
extern const float g_litDimGearBlue;                        /* 0.1f */
extern const float g_litGearAlpha;                          /* 0.9f */

/* src/data/physics_floats.c */
extern const float g_litPiCopy1, g_litPiCopy2, g_litPiCopy3, g_litPiCopy4, g_litPiCopy5,
    g_litPiCopy6;

/* src/data/mesh_floats.c and movie_floats.c */
extern const float g_litCameraNearPlane;                    /* 0.1f */
extern const float g_litCameraFarPlane;                     /* 550.0f */
extern const volatile float g_litShadowClipOffset;          /* 0.005f */
extern const float g_litShadowLift;                         /* 0.02f */
extern const float g_litFirstLevelSize;                     /* 0.2f */
extern const volatile float g_litSecondLevelSize;           /* 0.1f */
extern const float g_litBackgroundScale;                    /* 0.01f */
extern const float g_litMeshAlphaReference;                 /* 0.2f */

/* src/data/renderer_floats.c */
extern const float g_litGlobalAmbient;                      /* 0.2f */
extern const float g_litMaterialAmbient;                    /* 0.2f */
extern const float g_litMaterialDiffuse;                    /* 0.8f */
extern const float g_litDepthScale32;                       /* 4294836224.0f */
extern const float g_litDepthScale24;                       /* 16776191.0f */
extern const float g_litDepthScale16;                       /* 65531.0f */
extern const float g_litClipMargin;                         /* 0.1f */

#endif
