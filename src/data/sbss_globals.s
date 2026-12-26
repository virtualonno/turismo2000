/* Small uninitialized variables, then the type information of the classes without a base.
 * Section: .sbss (0x002B2F80..0x002B3084, 260 bytes)
 */

	.section .sbss,"aw",@nobits
	.p2align 3

	.macro	variable name, size
	.globl	\name
	.type	\name,@object
	.size	\name,\size
\name:
	.space	\size
	.endm

/* The menu and its widgets. */
	variable g_menuSequenceBank, 4
	variable g_menuObjectHeapMemory, 4
	variable g_menuTransitionSignal, 4
	variable g_menuSideRuler, 4
	variable g_menuMovieImage, 4
	variable g_menuTitleLogo, 4
	variable g_menuPressStart, 4
	variable g_menuPressStartLight, 4
	variable g_menuColorNameLight, 4
	variable g_menuCaptionSpawner, 4
	variable g_menuCornerLeftImage, 4
	variable g_menuCornerRightImage, 4
	variable g_menuRisingImageSpawner, 4
	variable g_menuNormalItem, 4
	variable g_menuRacingItem, 4
	variable g_menuBlur, 4
	variable g_menuAutomaticItem, 4
	variable g_menuManualItem, 4
	variable g_menuVibrationOnItem, 4
	variable g_menuVibrationOffItem, 4
	variable g_menuVibrationTitle, 4

/* The buffers of the movie player, tmpmpeg.cpp. */
	variable voBufData, 4
	variable voBufTag, 4
	variable viBufTag, 4
	variable mpegWork, 4
	variable defStack, 4
	variable readBuf, 4
	variable audioBuff, 4
	variable viBufData, 4
	variable videoDecStack, 4
	variable timeStamp, 4

	variable g_particleRandomState, 4

/* A type function fills the one of its class on the first call. */
	variable __ti17ControlDevicePort, 8
	variable __ti10GameObject, 8
	variable __ti11displayMpeg, 8
	variable __tiQ29gt2k_menu6Object, 8
	variable __ti11RaceDisplay, 8
	variable __ti12RaceEntryCar, 8
	variable __ti13RaceEntryBase, 8
	variable __ti9RacePause, 8
	variable __ti10CameraBase, 8
	variable __ti7Control, 8
	variable __ti14_UnitArenaBase, 8
	variable __ti16MaterialCallback, 8
	variable __tiQ26pdistd9Allocator, 8
	variable gPrintFormatTargetBaseTypeInfo, 8
	variable __ti9exception, 8
	variable __ti9type_info, 8

	variable errno, 4
