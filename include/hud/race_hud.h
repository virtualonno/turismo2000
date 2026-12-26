#ifndef RACE_HUD_H
#define RACE_HUD_H

/* The GS receives a square image, but each position uses only its first
   34 rows. Successive DMA sources therefore overlap by 30 rows. */
enum { POSITION_WIDTH = 64, POSITION_ROWS = 34, POSITION_COUNT = 6 };

extern unsigned int g_tachometerFace[128][128];

extern float g_tachometerVertices[12];
extern unsigned int g_tachometerColors[4];
extern float g_tachometerUv[8];

extern float g_needleTipVertices[12];
extern unsigned int g_needleTipColors[4];
extern float g_needleTailVertices[12];
extern unsigned int g_needleTailColors[4];

extern float g_gearPanelVertices[12];
extern unsigned int g_gearPanelColors[4];

extern unsigned int g_positionPixels[256][POSITION_WIDTH];

extern float g_positionVertices[12];
extern unsigned int g_positionColors[4];
extern unsigned int g_positionShadowColors[4];
extern float g_positionUv[8];

#endif
