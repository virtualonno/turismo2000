#ifndef TYPE_INFO_H
#define TYPE_INFO_H

/* GNU v2 RTTI records and lazy initializer functions (2 words for root classes,
 * 3 words for single-inheritance subclasses initialized after their base). */

namespace std { class type_info; }

extern "C" void __rtti_user(void *record, const char *name);
extern "C" void __rtti_si(void *record, const char *name, const std::type_info *baseRecord);

extern "C" int *getUnitArenaBaseTypeInfo() __asm__("__tf14_UnitArenaBase");
extern int __ti14_UnitArenaBase[2];

extern "C" int *getUnitArena64TypeInfo() __asm__("__tft9UnitArena1Ui64");
extern int __tit9UnitArena1Ui64[3];

extern "C" int *getAllocatorTypeInfo() __asm__("__tfQ26pdistd9Allocator");
extern int __tiQ26pdistd9Allocator[2];

extern "C" int *getGameObjectTypeInfo() __asm__("__tf10GameObject");
extern int __ti10GameObject[2];

extern "C" int *getOpeningImageTypeInfo() __asm__("__tf12OpeningImage");
extern int __ti12OpeningImage[3];

extern "C" int *getRaceBaseTypeInfo() __asm__("__tf8RaceBase");
extern int __ti8RaceBase[3];

extern "C" int *getRaceEntryBaseTypeInfo() __asm__("__tf13RaceEntryBase");
extern int __ti13RaceEntryBase[2];

extern "C" int *getRacePS2FestivalTypeInfo() __asm__("__tf15RacePS2Festival");
extern int __ti15RacePS2Festival[3];

extern "C" int *getRacePS2FestivalEntryTypeInfo() __asm__("__tf20RacePS2FestivalEntry");
extern int __ti20RacePS2FestivalEntry[3];

extern "C" int *getRaceDisplayTypeInfo() __asm__("__tf11RaceDisplay");
extern int __ti11RaceDisplay[2];

extern "C" int *getRacePauseTypeInfo() __asm__("__tf9RacePause");
extern int __ti9RacePause[2];

extern "C" int *getControlTypeInfo() __asm__("__tf7Control");
extern int __ti7Control[2];

extern "C" int *getRaceInputTypeInfo() __asm__("__tf9RaceInput");
extern int __ti9RaceInput[3];

extern "C" int *getControlDevicePortTypeInfo() __asm__("__tf17ControlDevicePort");
extern int __ti17ControlDevicePort[2];

extern "C" int *getPSPortTypeInfo() __asm__("__tfQ219ControlManagerClass6PSPort");
extern int __tiQ219ControlManagerClass6PSPort[3];

extern "C" int *getCameraBaseTypeInfo() __asm__("__tf10CameraBase");
extern int __ti10CameraBase[2];

extern "C" int *getRaceCameraBaseTypeInfo() __asm__("__tf14RaceCameraBase");
extern int __ti14RaceCameraBase[3];

extern "C" int *getAutomobileCameraTypeInfo() __asm__("__tf16AutomobileCamera");
extern int __ti16AutomobileCamera[3];

extern "C" int *getCourseCameraTypeInfo() __asm__("__tf12CourseCamera");
extern int __ti12CourseCamera[3];

extern "C" int *getCameraSwitcherTypeInfo() __asm__("__tf14CameraSwitcher");
extern int __ti14CameraSwitcher[3];

extern "C" int *getSimpleCameraBaseTypeInfo() __asm__("__tf16SimpleCameraBase");
extern int __ti16SimpleCameraBase[3];

extern "C" int *getMenuCarCameraTypeInfo() __asm__("__tf13MenuCarCamera");
extern int __ti13MenuCarCamera[3];

extern "C" int *getDynamicEnvmapCameraTypeInfo() __asm__("__tf19DynamicEnvmapCamera");
extern int __ti19DynamicEnvmapCamera[3];

extern "C" int *getMaterialCallbackTypeInfo() __asm__("__tf16MaterialCallback");
extern int __ti16MaterialCallback[2];

extern "C" int *getCarModelMaterialCallbackTypeInfo() __asm__("__tf24CarModelMaterialCallback");
extern int __ti24CarModelMaterialCallback[3];

extern "C" int *getDisplayMpegTypeInfo() __asm__("__tf11displayMpeg");
extern int __ti11displayMpeg[2];

extern "C" int *getDisplayMpegPath2TypeInfo() __asm__("__tf16displayMpegPath2");
extern int g_displayMpegPathTwoTypeInfo[3] __asm__("__ti16displayMpegPath2");

extern "C" int *getDisplayMpegPath3TypeInfo() __asm__("__tf16displayMpegPath3");
extern int g_displayMpegPathThreeTypeInfo[3] __asm__("__ti16displayMpegPath3");

#endif
