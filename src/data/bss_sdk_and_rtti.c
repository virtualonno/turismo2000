/* The uninitialized data of libkernl, the type information of the classes with a base, and the
 * state of the PGL library. Records that only one unit knows are plain bytes here.
 * Section: .bss (0x006ED680..0x006F0E54, 14292 bytes)
 */

/* A type function fills the one of its class on the first call. */
struct TypeInfo {
    const char *name;
    const void *vtable;
    const void *base;
    int unused12;
};

struct SdkAndRttiBss {
    /* kernel_io.c and sif_command.c */
    int ttyReadRing[68];                        /* struct TtyRing */
    int ttyState[12];                           /* struct TtyState */
    char ttyWriteBuffer[320];
    char ttyReadBuffer[320];
    char consoleLine[128];

    /* sif_dispatch.c and sif_registers.c */
    unsigned char sifCmdReceiveBuffer[128];
    unsigned char sifCmdSecondaryBuffer[64];
    int sifCmdAddressPacket[5];                 /* sceSifCmdCSData */
    int sifCmdDmaHandlerId;
    int sifCmdState[10];                        /* struct SifCmdState */
    int sifCmdSystemHandlers[32][2];            /* sceSifCmdData */
    unsigned int sifSregs[32];

    /* sif_rpc.c */
    unsigned char sifRpcPackets[32][64];        /* struct SifRpcPacket */
    unsigned char sifRpcReplies[32][64];        /* struct SifRpcReply */
    unsigned char sifRpcIndexedReplies[32][64];
    int sifRpcState[16];                        /* struct SifRpcState */

    /* file_rpc.c */
    unsigned char fileRpcRequest[1088];         /* union FileRpcRequest */
    int fileRpcResult[16];
    unsigned char fileReadEdges[64];            /* struct FileReadEdges */
    int fileSlots[16][4];                       /* struct FileSlot */
    int fileRpcClient[10];                      /* sceSifClientData */
    int unused9448[6];
    int iopHeapRpcClient[10];                   /* sceSifClientData */
    int unused9512[6];
    int iopHeapRpcResult[16];
    int iopHeapAllocRequest[16];
    int iopHeapFreeRequest[16];
    unsigned char iopHeapLoadRequest[256];      /* struct IopHeapLoadRequest */
    unsigned char loadFileRpcPacket[512];       /* union LoadFilePacket */
    int loadFileRpcClient[10];                  /* sceSifClientData */
    int unused10536[6];
    unsigned char iopResetPacket[104];          /* struct IopResetPacket */

    struct TypeInfo unitArenaSixtyFour;
    struct TypeInfo openingImage;
    struct TypeInfo topMenu;
    struct TypeInfo image1;
    struct TypeInfo singleTrackRectangle;
    struct TypeInfo transitive2;
    struct TypeInfo texEnd;
    struct TypeInfo texBegin;
    struct TypeInfo image2;
    struct TypeInfo taikenSequence;
    struct TypeInfo transitive1;
    struct TypeInfo rulerMpeg;
    struct TypeInfo rulerUnit;
    struct TypeInfo selectColorUnit;
    struct TypeInfo model;
    struct TypeInfo mpegImage;
    struct TypeInfo sideRuler;
    struct TypeInfo peakLight;
    struct TypeInfo cameraMan;
    struct TypeInfo timer;
    struct TypeInfo blur2D;
    struct TypeInfo drawable;
    struct TypeInfo objectRoot;
    struct TypeInfo raceBase;
    struct TypeInfo raceInput;
    struct TypeInfo racePS2Festival;
    struct TypeInfo racePS2FestivalEntry;
    struct TypeInfo dynamicEnvmapCamera;
    struct TypeInfo automobileCamera;
    struct TypeInfo courseCamera;
    struct TypeInfo raceCameraBase;
    struct TypeInfo cameraSwitcher;
    struct TypeInfo menuCarCamera;
    struct TypeInfo simpleCameraBase;
    struct TypeInfo psPort;
    struct TypeInfo carModelMaterialCallback;
    struct TypeInfo displayMpegPath3;
    struct TypeInfo displayMpegPath2;
    int unused11272[14];

    int pglContext[640];                        /* struct PglContext */
    int pglDisplay[42];                         /* struct PglDisplayState */

    struct TypeInfo printTarget;
    struct TypeInfo badException;
    struct TypeInfo badAlloc;
    struct TypeInfo badTypeid;
    struct TypeInfo badCast;
    struct TypeInfo userTypeInfo;
    struct TypeInfo siTypeInfo;
    struct TypeInfo classTypeInfo;
    struct TypeInfo funcTypeInfo;
    struct TypeInfo attrTypeInfo;
    struct TypeInfo ptmfTypeInfo;
    struct TypeInfo arrayTypeInfo;
    struct TypeInfo pointerTypeInfo;
    struct TypeInfo ptmdTypeInfo;
    int builtinTypeInfo[3];                     /* the first three members of a TypeInfo */
};

struct SdkAndRttiBss g_sdkAndRttiBss __attribute__((section(".bss"), aligned(64)));

__asm__(".globl gTtyReadRing\ngTtyReadRing = g_sdkAndRttiBss + 0\n");
__asm__(".globl gTtyState\ngTtyState = g_sdkAndRttiBss + 272\n");
__asm__(".globl gTtyWriteBuffer\ngTtyWriteBuffer = g_sdkAndRttiBss + 320\n");
__asm__(".globl gTtyReadBuffer\ngTtyReadBuffer = g_sdkAndRttiBss + 640\n");
__asm__(".globl gConsoleLine\ngConsoleLine = g_sdkAndRttiBss + 960\n");
__asm__(".globl gSifCmdReceiveBuffer\ngSifCmdReceiveBuffer = g_sdkAndRttiBss + 1088\n");
__asm__(".globl gSifCmdSecondaryBuffer\ngSifCmdSecondaryBuffer = g_sdkAndRttiBss + 1216\n");
__asm__(".globl gSifCmdAddressPacket\ngSifCmdAddressPacket = g_sdkAndRttiBss + 1280\n");
__asm__(".globl gSifCmdDmaHandlerId\ngSifCmdDmaHandlerId = g_sdkAndRttiBss + 1300\n");
__asm__(".globl gSifCmdState\ngSifCmdState = g_sdkAndRttiBss + 1304\n");
__asm__(".globl gSifCmdSystemHandlers\ngSifCmdSystemHandlers = g_sdkAndRttiBss + 1344\n");
__asm__(".globl gSifSregs\ngSifSregs = g_sdkAndRttiBss + 1600\n");
__asm__(".globl gSifRpcPackets\ngSifRpcPackets = g_sdkAndRttiBss + 1728\n");
__asm__(".globl gSifRpcReplies\ngSifRpcReplies = g_sdkAndRttiBss + 3776\n");
__asm__(".globl gSifRpcIndexedReplies\ngSifRpcIndexedReplies = g_sdkAndRttiBss + 5824\n");
__asm__(".globl gSifRpcState\ngSifRpcState = g_sdkAndRttiBss + 7872\n");
__asm__(".globl gFileRpcRequest\ngFileRpcRequest = g_sdkAndRttiBss + 7936\n");
__asm__(".globl gFileRpcResult\ngFileRpcResult = g_sdkAndRttiBss + 9024\n");
__asm__(".globl gFileReadEdges\ngFileReadEdges = g_sdkAndRttiBss + 9088\n");
__asm__(".globl gFileSlots\ngFileSlots = g_sdkAndRttiBss + 9152\n");
__asm__(".globl gFileRpcClient\ngFileRpcClient = g_sdkAndRttiBss + 9408\n");
__asm__(".globl gIopHeapRpcClient\ngIopHeapRpcClient = g_sdkAndRttiBss + 9472\n");
__asm__(".globl gIopHeapRpcResult\ngIopHeapRpcResult = g_sdkAndRttiBss + 9536\n");
__asm__(".globl gIopHeapAllocRequest\ngIopHeapAllocRequest = g_sdkAndRttiBss + 9600\n");
__asm__(".globl gIopHeapFreeRequest\ngIopHeapFreeRequest = g_sdkAndRttiBss + 9664\n");
__asm__(".globl gIopHeapLoadRequest\ngIopHeapLoadRequest = g_sdkAndRttiBss + 9728\n");
__asm__(".globl gLoadFileRpcPacket\ngLoadFileRpcPacket = g_sdkAndRttiBss + 9984\n");
__asm__(".globl gLoadFileRpcClient\ngLoadFileRpcClient = g_sdkAndRttiBss + 10496\n");
__asm__(".globl gIopResetPacket\ngIopResetPacket = g_sdkAndRttiBss + 10560\n");
__asm__(".globl __tit9UnitArena1Ui64\n__tit9UnitArena1Ui64 = g_sdkAndRttiBss + 10664\n");
__asm__(".globl __ti12OpeningImage\n__ti12OpeningImage = g_sdkAndRttiBss + 10680\n");
__asm__(".globl __tiQ29gt2k_menu7TopMenu\n__tiQ29gt2k_menu7TopMenu = g_sdkAndRttiBss + 10696\n");
__asm__(".globl __tiQ29gt2k_menut5Image1i1\n__tiQ29gt2k_menut5Image1i1 = g_sdkAndRttiBss + 10712\n");
__asm__(".globl __tiQ29gt2k_menut9Rectangle1i1\n__tiQ29gt2k_menut9Rectangle1i1 = g_sdkAndRttiBss + 10728\n");
__asm__(".globl __tiQ29gt2k_menut10Transitive1i2\n__tiQ29gt2k_menut10Transitive1i2 = g_sdkAndRttiBss + 10744\n");
__asm__(".globl __tiQ29gt2k_menu6TexEnd\n__tiQ29gt2k_menu6TexEnd = g_sdkAndRttiBss + 10760\n");
__asm__(".globl __tiQ29gt2k_menu8TexBegin\n__tiQ29gt2k_menu8TexBegin = g_sdkAndRttiBss + 10776\n");
__asm__(".globl __tiQ29gt2k_menut5Image1i2\n__tiQ29gt2k_menut5Image1i2 = g_sdkAndRttiBss + 10792\n");
__asm__(".globl __tiQ29gt2k_menu14TaikenSequence\n__tiQ29gt2k_menu14TaikenSequence = g_sdkAndRttiBss + 10808\n");
__asm__(".globl __tiQ29gt2k_menut10Transitive1i1\n__tiQ29gt2k_menut10Transitive1i1 = g_sdkAndRttiBss + 10824\n");
__asm__(".globl __tiQ29gt2k_menu9RulerMpeg\n__tiQ29gt2k_menu9RulerMpeg = g_sdkAndRttiBss + 10840\n");
__asm__(".globl __tiQ29gt2k_menu9RulerUnit\n__tiQ29gt2k_menu9RulerUnit = g_sdkAndRttiBss + 10856\n");
__asm__(".globl __tiQ29gt2k_menu15SelectColorUnit\n__tiQ29gt2k_menu15SelectColorUnit = g_sdkAndRttiBss + 10872\n");
__asm__(".globl __tiQ29gt2k_menu5Model\n__tiQ29gt2k_menu5Model = g_sdkAndRttiBss + 10888\n");
__asm__(".globl __tiQ29gt2k_menu9MpegImage\n__tiQ29gt2k_menu9MpegImage = g_sdkAndRttiBss + 10904\n");
__asm__(".globl __tiQ29gt2k_menu9SideRuler\n__tiQ29gt2k_menu9SideRuler = g_sdkAndRttiBss + 10920\n");
__asm__(".globl __tiQ29gt2k_menu9PeakLight\n__tiQ29gt2k_menu9PeakLight = g_sdkAndRttiBss + 10936\n");
__asm__(".globl __tiQ29gt2k_menu9CameraMan\n__tiQ29gt2k_menu9CameraMan = g_sdkAndRttiBss + 10952\n");
__asm__(".globl __tiQ29gt2k_menu5Timer\n__tiQ29gt2k_menu5Timer = g_sdkAndRttiBss + 10968\n");
__asm__(".globl __tiQ29gt2k_menu6Blur2D\n__tiQ29gt2k_menu6Blur2D = g_sdkAndRttiBss + 10984\n");
__asm__(".globl __tiQ29gt2k_menu8Drawable\n__tiQ29gt2k_menu8Drawable = g_sdkAndRttiBss + 11000\n");
__asm__(".globl __tiQ29gt2k_menu10ObjectRoot\n__tiQ29gt2k_menu10ObjectRoot = g_sdkAndRttiBss + 11016\n");
__asm__(".globl __ti8RaceBase\n__ti8RaceBase = g_sdkAndRttiBss + 11032\n");
__asm__(".globl __ti9RaceInput\n__ti9RaceInput = g_sdkAndRttiBss + 11048\n");
__asm__(".globl __ti15RacePS2Festival\n__ti15RacePS2Festival = g_sdkAndRttiBss + 11064\n");
__asm__(".globl __ti20RacePS2FestivalEntry\n__ti20RacePS2FestivalEntry = g_sdkAndRttiBss + 11080\n");
__asm__(".globl __ti19DynamicEnvmapCamera\n__ti19DynamicEnvmapCamera = g_sdkAndRttiBss + 11096\n");
__asm__(".globl __ti16AutomobileCamera\n__ti16AutomobileCamera = g_sdkAndRttiBss + 11112\n");
__asm__(".globl __ti12CourseCamera\n__ti12CourseCamera = g_sdkAndRttiBss + 11128\n");
__asm__(".globl __ti14RaceCameraBase\n__ti14RaceCameraBase = g_sdkAndRttiBss + 11144\n");
__asm__(".globl __ti14CameraSwitcher\n__ti14CameraSwitcher = g_sdkAndRttiBss + 11160\n");
__asm__(".globl __ti13MenuCarCamera\n__ti13MenuCarCamera = g_sdkAndRttiBss + 11176\n");
__asm__(".globl __ti16SimpleCameraBase\n__ti16SimpleCameraBase = g_sdkAndRttiBss + 11192\n");
__asm__(".globl __tiQ219ControlManagerClass6PSPort\n__tiQ219ControlManagerClass6PSPort = g_sdkAndRttiBss + 11208\n");
__asm__(".globl __ti24CarModelMaterialCallback\n__ti24CarModelMaterialCallback = g_sdkAndRttiBss + 11224\n");
__asm__(".globl __ti16displayMpegPath3\n__ti16displayMpegPath3 = g_sdkAndRttiBss + 11240\n");
__asm__(".globl __ti16displayMpegPath2\n__ti16displayMpegPath2 = g_sdkAndRttiBss + 11256\n");
__asm__(".globl gPglContext\ngPglContext = g_sdkAndRttiBss + 11328\n");
__asm__(".globl gPglDisplay\ngPglDisplay = g_sdkAndRttiBss + 13888\n");
__asm__(".globl gPrintTargetTypeInfo\ngPrintTargetTypeInfo = g_sdkAndRttiBss + 14056\n");
__asm__(".globl __ti13bad_exception\n__ti13bad_exception = g_sdkAndRttiBss + 14072\n");
__asm__(".globl __ti9bad_alloc\n__ti9bad_alloc = g_sdkAndRttiBss + 14088\n");
__asm__(".globl __ti10bad_typeid\n__ti10bad_typeid = g_sdkAndRttiBss + 14104\n");
__asm__(".globl __ti8bad_cast\n__ti8bad_cast = g_sdkAndRttiBss + 14120\n");
__asm__(".globl __ti16__user_type_info\n__ti16__user_type_info = g_sdkAndRttiBss + 14136\n");
__asm__(".globl __ti14__si_type_info\n__ti14__si_type_info = g_sdkAndRttiBss + 14152\n");
__asm__(".globl __ti17__class_type_info\n__ti17__class_type_info = g_sdkAndRttiBss + 14168\n");
__asm__(".globl __ti16__func_type_info\n__ti16__func_type_info = g_sdkAndRttiBss + 14184\n");
__asm__(".globl __ti16__attr_type_info\n__ti16__attr_type_info = g_sdkAndRttiBss + 14200\n");
__asm__(".globl __ti16__ptmf_type_info\n__ti16__ptmf_type_info = g_sdkAndRttiBss + 14216\n");
__asm__(".globl __ti17__array_type_info\n__ti17__array_type_info = g_sdkAndRttiBss + 14232\n");
__asm__(".globl __ti19__pointer_type_info\n__ti19__pointer_type_info = g_sdkAndRttiBss + 14248\n");
__asm__(".globl __ti16__ptmd_type_info\n__ti16__ptmd_type_info = g_sdkAndRttiBss + 14264\n");
__asm__(".globl __ti19__builtin_type_info\n__ti19__builtin_type_info = g_sdkAndRttiBss + 14280\n");
