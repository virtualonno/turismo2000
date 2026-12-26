/* Tables that collect2 adds to the link: the exception frame tables of the C++ units and the
 * lists of global constructors and destructors.
 * Section: .data (0x00266300..0x00266564)
 */


typedef void (*EntryPoint)(void);

/* Frame tables; the compiler names each after the first symbol of its unit. */
extern char mainFrames[] __asm__("_GLOBAL_$F$initializeCarData");
extern char openingImageFrames[] __asm__("_GLOBAL_$F$update__12OpeningImage");
extern char dmaBuffersFrames[] __asm__("_GLOBAL_$F$__16DmaPacketBuffers");
extern char gameObjectFrames[] __asm__("_GLOBAL_$F$runFrameThread");
extern char soundBanksFrames[] __asm__("_GLOBAL_$F$getMenuSequenceBank");
extern char topMenuFrames[] __asm__("_GLOBAL_$F$update__Q29gt2k_menu7TopMenu");
extern char taikenSequenceFrames[] __asm__("_GLOBAL_$F$clearMenuTransitionSignal");
extern char rulerMpegFrames[] __asm__("_GLOBAL_$F$draw__Q29gt2k_menu9RulerMpeg");
extern char rulerUnitFrames[] __asm__("_GLOBAL_$F$draw__Q29gt2k_menu9RulerUnit");
extern char selectColorUnitFrames[] __asm__("_GLOBAL_$F$update__Q29gt2k_menu15SelectColorUnit");
extern char menuModelFrames[] __asm__("_GLOBAL_$F$update__Q29gt2k_menu5Model");
extern char mpegImageFrames[] __asm__("_GLOBAL_$F$buildTexCoords__Q29gt2k_menu9MpegImagePA1_f");
extern char sideRulerFrames[] __asm__("_GLOBAL_$F$buildVertices__Q29gt2k_menu9SideRulerPA2_ff");
extern char peakLightFrames[] __asm__("_GLOBAL_$F$draw__Q29gt2k_menu9PeakLight");
extern char cameraManFrames[] __asm__("_GLOBAL_$F$setCameraAngles__Q29gt2k_menu9CameraMan");
extern char menuRangeFrames[] __asm__("_GLOBAL_$F$step__Q29gt2k_menu9MenuRangei");
extern char menuTimerFrames[] __asm__("_GLOBAL_$F$update__Q29gt2k_menu5Timer");
extern char showroomFrames[] __asm__("_GLOBAL_$F$initialize__12MenuShowroom");
extern char menuMovieFrames[] __asm__("_GLOBAL_$F$open__9MenuMoviePCciiii");
extern char blur2dFrames[] __asm__("_GLOBAL_$F$draw__Q29gt2k_menu6Blur2D");
extern char menuDrawablesFrames[] __asm__("_GLOBAL_$F$downsampleMenuTextureInStages");
extern char menuObjectFrames[] __asm__("_GLOBAL_$F$insertAfter__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object");
extern char menuScriptFrames[] __asm__("_GLOBAL_$F$next__Q29gt2k_menu11ScriptTrackPC17MenuScriptCommandPQ29gt2k_menu8Drawable");
extern char menuStubFrames[] __asm__("_GLOBAL_$F$constructMenuNothing__Fv");
extern char attractMovieFrames[] __asm__("_GLOBAL_$F$playAttractMovie");
extern char courseLoaderFrames[] __asm__("_GLOBAL_$F$initializeCourseArena");
extern char courseSurfaceFrames[] __asm__("_GLOBAL_$F$getCameraPathEnd");
extern char entryFactoryFrames[] __asm__("_GLOBAL_$F$addRaceHeapMemory__FPvUi");
extern char entryListFrames[] __asm__("_GLOBAL_$F$__11RaceContext");
extern char raceFestivalFrames[] __asm__("_GLOBAL_$F$__20RacePS2FestivalEntry");
extern char texturePoolFrames[] __asm__("_GLOBAL_$F$__8UTexPool");
extern char courseBackgroundFrames[] __asm__("_GLOBAL_$F$drawEnvironmentScene");
extern char raceBaseFrames[] __asm__("_GLOBAL_$F$__8RaceBase");
extern char raceDisplayFrames[] __asm__("_GLOBAL_$F$_$_11RaceDisplay");
extern char raceEntryFrames[] __asm__("_GLOBAL_$F$__12RaceEntryCar");
extern char raceInputFrames[] __asm__("_GLOBAL_$F$rewindRaceInputRecording__Fv");
extern char entrySoundFrames[] __asm__("_GLOBAL_$F$__10EntrySound");
extern char racePauseFrames[] __asm__("_GLOBAL_$F$__9RacePause");
extern char backgroundQuadFrames[] __asm__("_GLOBAL_$F$beginEnvironmentMapDraw__Fv");
extern char raceHudFrames[] __asm__("_GLOBAL_$F$drawTachometerFace__Fv");
extern char modelSetupFrames[] __asm__("_GLOBAL_$F$buildCarPhysicsForModel");
extern char carSetupFrames[] __asm__("_GLOBAL_$F$fixedMulQ12__Fii");
extern char enginePerformanceFrames[] __asm__("_GLOBAL_$F$computeTurboStageBoost");
extern char transmissionFrames[] __asm__("_GLOBAL_$F$decodeDifferentialTypeCodes__FP7CarSpec");
extern char tireDimensionsFrames[] __asm__("_GLOBAL_$F$calculateTireDimensions__FPC7CarSpeciPsT2T2");
extern char gearRatiosFrames[] __asm__("_GLOBAL_$F$calculateGearRatios");
extern char hudDigitsFrames[] __asm__("_GLOBAL_$F$g_defaultRaceSettings");
extern char drivetrainFrames[] __asm__("_GLOBAL_$F$computeSpeedDifferenceGain__Fi");
extern char suspensionMotionFrames[] __asm__("_GLOBAL_$F$clearRaceVehicle__FP11RaceVehicle");
extern char raceStepFrames[] __asm__("_GLOBAL_$F$getCourseLengthFixed");
extern char axisQ12Frames[] __asm__("_GLOBAL_$F$buildOrientationAxesQ12");
extern char curveTableFrames[] __asm__("_GLOBAL_$F$interpolateIntCurve");
extern char curveShortFrames[] __asm__("_GLOBAL_$F$interpolateCurve");
extern char curvePairFrames[] __asm__("_GLOBAL_$F$interpolateCurvePair");
extern char feedbackCurveFrames[] __asm__("_GLOBAL_$F$loadEnvironmentSettings__Fv");
extern char aeroFrames[] __asm__("_GLOBAL_$F$computeDynamicPressure");
extern char vehicleInitFrames[] __asm__("_GLOBAL_$F$setCarWrongWayWarning");
extern char enemyLineFrames[] __asm__("_GLOBAL_$F$resolveCourseLinePointSection__FP10RaceCourseiii");
extern char steeringFeedbackFrames[] __asm__("_GLOBAL_$F$updateVehicleFeedback");
extern char angleStepFrames[] __asm__("_GLOBAL_$F$updateSmoothedYawAndPitch");
extern char engineLimitsFrames[] __asm__("_GLOBAL_$F$computeThrottleOutput");
extern char vehicleSettingsFrames[] __asm__("_GLOBAL_$F$loadAiDriverSettings__FP16AiDriverSettingsi");
extern char aiDriverFrames[] __asm__("_GLOBAL_$F$updateClutchEngagement__FP8CarStateP11DriverInputP11GearRequesti");
extern char aiLineControlFrames[] __asm__("_GLOBAL_$F$hasCarFinished__FP14RaceSimulationi");
extern char gearShiftFrames[] __asm__("_GLOBAL_$F$setCarGear");
extern char differentialFrames[] __asm__("_GLOBAL_$F$computeVariableRatioEngineOutput__FP11RaceVehicleP8CarState");
extern char wheelDirectionFrames[] __asm__("_GLOBAL_$F$updateWheelSteerDirections");
extern char suspensionFrames[] __asm__("_GLOBAL_$F$sampleSurfaceWave__Fiis");
extern char bodyCornersFrames[] __asm__("_GLOBAL_$F$computeCarWorldCorners");
extern char wheelOffsetsFrames[] __asm__("_GLOBAL_$F$computeWheelVerticalOffsets");
extern char wheelMagnitudeFrames[] __asm__("_GLOBAL_$F$updateWheelGroundSpeeds");
extern char tireResponseFrames[] __asm__("_GLOBAL_$F$updateTireGrip__FP8CarState");
extern char wheelMotionFrames[] __asm__("_GLOBAL_$F$updateGroundPoseFromWheels");
extern char collisionGridFrames[] __asm__("_GLOBAL_$F$invalidateCornerPair");
extern char collisionStepFrames[] __asm__("_GLOBAL_$F$updateWallSlideSpeed__FP8CarState");
extern char raceGapsFrames[] __asm__("_GLOBAL_$F$configureGapTimeScaling");
extern char raceOrderFrames[] __asm__("_GLOBAL_$F$getAdjustedLap");
extern char raceTimingFrames[] __asm__("_GLOBAL_$F$resetRaceTiming");
extern char distanceApproxFrames[] __asm__("_GLOBAL_$F$approximateDistance2D");
extern char vehicleStubsFrames[] __asm__("_GLOBAL_$F$getRaceModeRuleClass__Fv");
extern char cameraModesFrames[] __asm__("_GLOBAL_$F$g_courseLineNames");
extern char steeringAssistFrames[] __asm__("_GLOBAL_$F$updateYawDeficitAndLateralSlip");
extern char carProximityFrames[] __asm__("_GLOBAL_$F$resetCarProximityState");
extern char courseSweepFrames[] __asm__("_GLOBAL_$F$probeCornerWallHits");
extern char lapTimeFrames[] __asm__("_GLOBAL_$F$formatLapTime");
extern char wheelSlipFrames[] __asm__("_GLOBAL_$F$applyBrakeControl");
extern char wheelContactGainFrames[] __asm__("_GLOBAL_$F$applyTractionControl");
extern char automobileCameraFrames[] __asm__("_GLOBAL_$F$__16AutomobileCamera");
extern char cameraBaseFrames[] __asm__("_GLOBAL_$F$_$_10CameraBase");
extern char courseCameraFrames[] __asm__("_GLOBAL_$F$__12CourseCamera");
extern char raceCameraFrames[] __asm__("_GLOBAL_$F$__14RaceCameraBase");
extern char cameraSwitcherFrames[] __asm__("_GLOBAL_$F$__14CameraSwitcher");
extern char menuCarCameraFrames[] __asm__("_GLOBAL_$F$update__13MenuCarCameraP7Control");
extern char simpleCameraFrames[] __asm__("_GLOBAL_$F$setFrustum__16SimpleCameraBasefffffff");
extern char soundVoiceParamsFrames[] __asm__("_GLOBAL_$F$playSoundSample__FP11SoundSampleiii");
extern char padManagerFrames[] __asm__("_GLOBAL_$F$initialize__19ControlManagerClass");
extern char controlFrames[] __asm__("_GLOBAL_$F$_$_7Control");
extern char padPortFrames[] __asm__("_GLOBAL_$F$open__Q219ControlManagerClass6PSPort");
extern char padFrames[] __asm__("g_padFrames");
extern char fontFrames[] __asm__("_GLOBAL_$F$rebaseFontFile");
extern char unitArenaFrames[] __asm__("_GLOBAL_$F$_$_14_UnitArenaBase");
extern char volumeReadFrames[] __asm__("_GLOBAL_$F$loadVolumeFile");
extern char discReadFrames[] __asm__("_GLOBAL_$F$readDiscSectors");
extern char volumeDirectoryFrames[] __asm__("_GLOBAL_$F$openVolume");
extern char displayFrames[] __asm__("_GLOBAL_$F$g_appDisplay");
extern char backgroundSurfaceFrames[] __asm__("_GLOBAL_$F$__17BackgroundSurface");
extern char bufferPoolFrames[] __asm__("_GLOBAL_$F$allocate__23TransientTextureBuffers");
extern char carModelFrames[] __asm__("_GLOBAL_$F$relocateCarModelFile");
extern char modelSubmitFrames[] __asm__("_GLOBAL_$F$drawCourseScene");
extern char meshSubmitFrames[] __asm__("_GLOBAL_$F$enableMeshReflection");
extern char materialCallbackFrames[] __asm__("_GLOBAL_$F$uploadReflectionImage__16MaterialCallback");
extern char tmpmpegFrames[] __asm__("_GLOBAL_$F$__7tmpMpeg");
extern char displayMpegPath3Frames[] __asm__("_GLOBAL_$F$handleMovieVblank");
extern char displayMpegPath2Frames[] __asm__("_GLOBAL_$F$init__16displayMpegPath2iiiiiiii");
extern char cdvdStreamFrames[] __asm__("_GLOBAL_$F$__10CdvdStream");
extern char allocatorFrames[] __asm__("_GLOBAL_$F$__Q26pdistd9AllocatorUi");
extern char sprintfFrames[] __asm__("_GLOBAL_$F$sprintf");
extern char vsprintfFrames[] __asm__("_GLOBAL_$F$put__11PrintTargeti");
extern char printFormatFrames[] __asm__("_GLOBAL_$F$constructPrintFormatTargetBase");
extern char allocatorDataFrames[] __asm__("g_allocatorDataFrames");
extern char ehFrames[] __asm__("_GLOBAL_$F$__default_terminate");
extern char exceptionFrames[] __asm__("_GLOBAL_$F$terminate__Fv");
extern char newFrames[] __asm__("_GLOBAL_$F$set_new_handler__FPFv_v");
extern char tinfoFrames[] __asm__("_GLOBAL_$F$_$_9type_info");
extern char tinfo2Frames[] __asm__("_GLOBAL_$F$before__C9type_infoRC9type_info");

extern void constructDmaPacketBuffers(void);
extern void constructMenuObjectHeap(void);
extern void constructMenuShowroom(void);
extern void constructMenuMovie(void);
extern void constructMenuObjectRootInstance(void);
extern void constructMenuNothing(void) __asm__("constructMenuNothing__Fv");
extern void constructCourseArena(void);
extern void constructRaceHeap(void) __asm__("constructRaceHeap__Fv");
extern void constructControlManager(void) __asm__("constructControlManager__Fv");
extern void constructGameFontInstance(void);
extern void constructAppDisplay(void) __asm__("_GLOBAL_$I$g_appDisplay");
extern void reg_frame(void);
extern void destroyMenuObjectHeap(void);
extern void destroyMenuShowroom(void);
extern void destroyMenuMovie(void);
extern void destroyMenuObjectRootInstance(void);
extern void destroyCourseArena(void);
extern void destroyRaceHeap(void) __asm__("destroyRaceHeap__Fv");
extern void destroyIdleControl(void) __asm__("destroyIdleControl__Fv");
extern void destroyAppDisplay(void) __asm__("_GLOBAL_$D$g_appDisplay");
extern void dereg_frame(void);

typedef struct Collect2Tables {
    void *frameTable[128];
    EntryPoint constructors[14];        /* count, entries, 0 */
    EntryPoint destructors[11];
} Collect2Tables;

Collect2Tables g_collect2Tables
    __attribute__((section(".data"), aligned(64))) = {
    /* 0x00266300: frame_table */
    {
        mainFrames, /* 0x00266564: src/boot/main.cpp */
        openingImageFrames, /* 0x00266638: src/boot/opening_image.cpp */
        dmaBuffersFrames, /* 0x002667b8: src/boot/dma_buffers.cpp */
        gameObjectFrames, /* 0x00266800: src/boot/game_object.cpp */
        soundBanksFrames, /* 0x00266a74: src/boot/sound_banks.cpp */
        topMenuFrames, /* 0x00266be0: src/boot/top_menu.cpp */
        taikenSequenceFrames, /* 0x00266d3c: src/boot/taiken_sequence.cpp */
        rulerMpegFrames, /* 0x002682fc: src/boot/ruler_mpeg.cpp */
        rulerUnitFrames, /* 0x002684c8: src/boot/ruler_unit.cpp */
        selectColorUnitFrames, /* 0x002686a8: src/boot/select_color_unit.cpp */
        menuModelFrames, /* 0x00268a00: src/boot/menu_model.cpp */
        mpegImageFrames, /* 0x00268b90: src/boot/mpeg_image.cpp */
        sideRulerFrames, /* 0x00268d10: src/boot/side_ruler.cpp */
        peakLightFrames, /* 0x00268fa0: src/boot/peak_light.cpp */
        cameraManFrames, /* 0x00269148: src/boot/camera_man.cpp */
        menuRangeFrames, /* 0x002692c0: src/boot/menu_range.cpp */
        menuTimerFrames, /* 0x002692e8: src/boot/menu_timer.cpp */
        showroomFrames, /* 0x00269930: src/boot/showroom.cpp */
        menuMovieFrames, /* 0x00269b9c: src/boot/menu_movie.cpp */
        blur2dFrames, /* 0x00269cc4: src/boot/blur_2d.cpp */
        menuDrawablesFrames, /* 0x00269e60: src/boot/menu_drawables.cpp */
        menuObjectFrames, /* 0x0026a664: src/boot/menu_object.cpp */
        menuScriptFrames, /* 0x0026ab50: src/boot/menu_script.cpp */
        menuStubFrames, /* 0x0026af2c: src/boot/menu_stub.cpp */
        attractMovieFrames, /* 0x0026af54: src/boot/attract_movie.cpp */
        courseLoaderFrames, /* 0x0026b20c: src/boot/course_loader.cpp */
        courseSurfaceFrames, /* 0x0026b6cc: src/boot/course_surface.cpp */
        entryFactoryFrames, /* 0x0026bff0: src/boot/entry_factory.cpp */
        entryListFrames, /* 0x0026c3f4: src/boot/entry_list.cpp */
        raceFestivalFrames, /* 0x0026c8d0: src/boot/race_festival.cpp */
        texturePoolFrames, /* 0x0026cbe0: src/boot/texture_pool.cpp */
        courseBackgroundFrames, /* 0x0026db20: src/boot/course_background.cpp */
        raceBaseFrames, /* 0x0026af9c: src/boot/race_base.cpp */
        raceDisplayFrames, /* 0x0026bacc: src/boot/race_display.cpp */
        raceEntryFrames, /* 0x0026bb5c: src/boot/race_entry.cpp */
        raceInputFrames, /* 0x0026c274: src/boot/race_input.cpp */
        entrySoundFrames, /* 0x0026c53c: src/boot/entry_sound.cpp */
        racePauseFrames, /* 0x0026c76c: src/boot/race_pause.cpp */
        backgroundQuadFrames, /* 0x0026da80: src/boot/background_quad.cpp */
        raceHudFrames, /* 0x0028dd60: src/boot/race_hud.cpp */
        modelSetupFrames, /* 0x0028e074: src/boot/model_setup.cpp */
        carSetupFrames, /* 0x0028e288: src/boot/car_setup.cpp */
        enginePerformanceFrames, /* 0x0028ecc0: src/boot/engine_performance.cpp */
        transmissionFrames, /* 0x0028eeec: src/boot/transmission.cpp */
        tireDimensionsFrames, /* 0x0028efa4: src/boot/tire_dimensions.cpp */
        gearRatiosFrames, /* 0x0028f014: src/boot/gear_ratios.cpp */
        hudDigitsFrames, /* 0x0028f170: src/data/hud_digits.cpp */
        drivetrainFrames, /* 0x0028fc1c: src/boot/drivetrain.cpp */
        suspensionMotionFrames, /* 0x002906cc: src/boot/suspension_motion.cpp */
        raceStepFrames, /* 0x00296948: src/boot/race_step.cpp */
        axisQ12Frames, /* 0x0028df10: src/boot/axis_q12.cpp */
        curveTableFrames, /* 0x0028dfe4: src/boot/curve_table.cpp */
        curveShortFrames, /* 0x0028e024: src/boot/curve_short.cpp */
        curvePairFrames, /* 0x0028e04c: src/boot/curve_pair.cpp */
        feedbackCurveFrames, /* 0x0028e1d4: src/boot/feedback_curve.cpp */
        aeroFrames, /* 0x0028e1fc: src/boot/aero.cpp */
        vehicleInitFrames, /* 0x0028e6a0: src/boot/vehicle_init.cpp */
        enemyLineFrames, /* 0x0028e8dc: src/boot/enemy_line.cpp */
        steeringFeedbackFrames, /* 0x0028eb78: src/boot/steering_feedback.cpp */
        angleStepFrames, /* 0x0028ec5c: src/boot/angle_step.cpp */
        engineLimitsFrames, /* 0x0028ee78: src/boot/engine_limits.cpp */
        vehicleSettingsFrames, /* 0x0028f1d8: src/boot/vehicle_settings.cpp */
        aiDriverFrames, /* 0x0028f364: src/boot/ai_driver.cpp */
        aiLineControlFrames, /* 0x0028f460: src/boot/ai_line_control.cpp */
        gearShiftFrames, /* 0x0028f9bc: src/boot/gear_shift.cpp */
        differentialFrames, /* 0x0028fa6c: src/boot/differential.cpp */
        wheelDirectionFrames, /* 0x00290000: src/boot/wheel_direction.cpp */
        suspensionFrames, /* 0x00290078: src/boot/suspension.cpp */
        bodyCornersFrames, /* 0x00290340: src/boot/body_corners.cpp */
        wheelOffsetsFrames, /* 0x00290388: src/boot/wheel_offsets.cpp */
        wheelMagnitudeFrames, /* 0x0029040c: src/boot/wheel_magnitude.cpp */
        tireResponseFrames, /* 0x00290460: src/boot/tire_response.cpp */
        wheelMotionFrames, /* 0x00290570: src/boot/wheel_motion.cpp */
        collisionGridFrames, /* 0x00290894: src/boot/collision_grid.cpp */
        collisionStepFrames, /* 0x00290bcc: src/boot/collision_step.cpp */
        raceGapsFrames, /* 0x00290d7c: src/boot/race_gaps.cpp */
        raceOrderFrames, /* 0x00290ea8: src/boot/race_order.cpp */
        raceTimingFrames, /* 0x00290fb4: src/boot/race_timing.cpp */
        distanceApproxFrames, /* 0x0028dfac: src/boot/distance_approx.cpp */
        vehicleStubsFrames, /* 0x0028e0ac: src/boot/vehicle_stubs.cpp */
        cameraModesFrames, /* 0x0028e89c: src/data/camera_modes.cpp */
        steeringAssistFrames, /* 0x0028f234: src/boot/steering_assist.cpp */
        carProximityFrames, /* 0x0029078c: src/boot/car_proximity.cpp */
        courseSweepFrames, /* 0x00290824: src/boot/course_sweep.cpp */
        lapTimeFrames, /* 0x00290d34: src/boot/lap_time.cpp */
        wheelSlipFrames, /* 0x0028f09c: src/boot/wheel_slip.cpp */
        wheelContactGainFrames, /* 0x0028f0cc: src/boot/wheel_contact_gain.cpp */
        automobileCameraFrames, /* 0x00296ad0: src/boot/automobile_camera.cpp */
        cameraBaseFrames, /* 0x00296c08: src/boot/camera_base.cpp */
        courseCameraFrames, /* 0x00296c98: src/boot/course_camera.cpp */
        raceCameraFrames, /* 0x00296dd0: src/boot/race_camera.cpp */
        cameraSwitcherFrames, /* 0x00296f90: src/boot/camera_switcher.cpp */
        menuCarCameraFrames, /* 0x002971a4: src/boot/menu_car_camera.cpp */
        simpleCameraFrames, /* 0x00297280: src/boot/simple_camera.cpp */
        soundVoiceParamsFrames, /* 0x0029a308: src/boot/sound_voice_params.cpp */
        padManagerFrames, /* 0x0029a784: src/boot/pad_manager.cpp */
        controlFrames, /* 0x0029a8b4: src/boot/control.cpp */
        padPortFrames, /* 0x0029aa14: src/boot/pad_port.cpp */
        padFrames, /* 0x0029aaf4: src/data/pad_frames.cpp */
        fontFrames, /* 0x0029ab1c: src/boot/font.cpp */
        unitArenaFrames, /* 0x0029abe4: src/boot/unit_arena.cpp */
        volumeReadFrames, /* 0x0029ad08: src/boot/volume_read.cpp */
        discReadFrames, /* 0x0029ad5c: src/boot/disc_read.cpp */
        volumeDirectoryFrames, /* 0x0029adc8: src/boot/volume_directory.cpp */
        displayFrames, /* 0x0029af28: src/boot/display.cpp */
        backgroundSurfaceFrames, /* 0x0029b0e4: src/boot/background_surface.cpp */
        bufferPoolFrames, /* 0x0029b330: src/boot/buffer_pool.cpp */
        carModelFrames, /* 0x0029b458: src/boot/car_model.cpp */
        modelSubmitFrames, /* 0x0029b6d8: src/boot/model_submit.cpp */
        meshSubmitFrames, /* 0x0029b808: src/boot/mesh_submit.cpp */
        materialCallbackFrames, /* 0x0029b978: src/boot/material_callback.cpp */
        tmpmpegFrames, /* 0x0029bd4c: src/boot/tmpmpeg.cpp */
        displayMpegPath3Frames, /* 0x0029c174: src/boot/display_mpeg_path3.cpp */
        displayMpegPath2Frames, /* 0x0029c37c: src/boot/display_mpeg_path2.cpp */
        cdvdStreamFrames, /* 0x0029c48c: src/boot/cdvd_stream.cpp */
        allocatorFrames, /* 0x0029eb70: src/boot/allocator.cpp */
        sprintfFrames, /* 0x0029ee44: src/boot/sprintf.cpp */
        vsprintfFrames, /* 0x0029ee7c: src/boot/vsprintf.cpp */
        printFormatFrames, /* 0x0029ed64: src/boot/print_format.cpp */
        allocatorDataFrames, /* 0x0029ed4c: src/data/allocator_frames.cpp */
        ehFrames, /* 0x0029f97c: src/lib/libgcc/_eh.c */
        exceptionFrames, /* 0x0029ff70: src/lib/libgcc/exception.cc */
        newFrames + 0xa0, /* 0x002a03b4: libgcc/opdel.cc, from the end of new.cc */
        newFrames + 0xe8, /* 0x002a03fc: libgcc/opnew.cc, from the end of new.cc */
        tinfoFrames, /* 0x002a044c: src/lib/libgcc/tinfo.cc */
        tinfo2Frames, /* 0x002a0858: src/lib/libgcc/tinfo2.cc */
        newFrames, /* 0x002a0314: src/lib/libgcc/new.cc */
        0
    },
    /* 0x00266500: __CTOR_LIST__ */
    {
        (EntryPoint)12,
        constructDmaPacketBuffers, /* 0x00200a28 */
        constructMenuObjectHeap, /* 0x00201460 */
        constructMenuShowroom, /* 0x0020f258 */
        constructMenuMovie, /* 0x0020f5a0 */
        constructMenuObjectRootInstance, /* 0x00211b00 */
        constructMenuNothing, /* 0x00212f78 */
        constructCourseArena, /* 0x00213810 */
        constructRaceHeap, /* 0x00216438 */
        constructControlManager, /* 0x00232550 */
        constructGameFontInstance, /* 0x00232ca0 */
        constructAppDisplay, /* 0x00233740 */
        reg_frame, /* 0x002000c0 */
        0
    },
    /* 0x00266538: __DTOR_LIST__ */
    {
        (EntryPoint)9,
        destroyMenuObjectHeap, /* 0x00201438 */
        destroyMenuShowroom, /* 0x0020f218 */
        destroyMenuMovie, /* 0x0020f548 */
        destroyMenuObjectRootInstance, /* 0x00211ad8 */
        destroyCourseArena, /* 0x002137e0 */
        destroyRaceHeap, /* 0x00216410 */
        destroyIdleControl, /* 0x00232528 */
        destroyAppDisplay, /* 0x002335d0 */
        dereg_frame, /* 0x002000f8 */
        0
    }
};

__asm__(".globl frame_table\nframe_table = g_collect2Tables\n");
__asm__(".globl __CTOR_LIST__\n__CTOR_LIST__ = g_collect2Tables + 512\n");
__asm__(".globl __DTOR_LIST__\n__DTOR_LIST__ = g_collect2Tables + 568\n");
