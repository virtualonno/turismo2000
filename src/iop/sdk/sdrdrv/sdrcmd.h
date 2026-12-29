#ifndef SDRDRV_SDRCMD_H
#define SDRDRV_SDRCMD_H

#define rSdInit                0x8000
#define rSdSetParam            0x8010
#define rSdGetParam            0x8020
#define rSdSetSwitch           0x8030
#define rSdGetSwitch           0x8040
#define rSdSetAddr             0x8050
#define rSdGetAddr             0x8060
#define rSdSetCoreAttr         0x8070
#define rSdGetCoreAttr         0x8080
#define rSdNote2Pitch          0x8090
#define rSdPitch2Note          0x80a0
#define rSdProcBatch           0x80b0
#define rSdProcBatchEx         0x80c0
#define rSdVoiceTrans          0x80d0
#define rSdBlockTrans          0x80e0
#define rSdVoiceTransStatus    0x80f0
#define rSdBlockTransStatus    0x8100
#define rSdSetTransCallback    0x8110
#define rSdSetIRQCallback      0x8120
#define rSdSetEffectAttr       0x8130
#define rSdGetEffectAttr       0x8140
#define rSdClearEffectWorkArea 0x8150

#endif /* SDRDRV_SDRCMD_H */
