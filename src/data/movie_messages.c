/* Texts of tmpmpeg.cpp. The source name in them is the one of the original file.
 * Section: .rodata (0x002ABB08..0x002AC038, 1328 bytes)
 */

typedef struct TmpMpegStrings {
    char bitStreamFileFmt[32];
    char sourceFileName[16];
    char videoOnlyMsg[16];
    char withAudioMsg[16];
    char finiStartMsg[24];
    char finiStateFmt[16];
    char finiWaitMainThreadMsg[48];
    char finiDeleteSemaphoreMsg[40];
    char finiFreeBigBufferMsg[40];
    char finiDeleteCdvdMsg[40];
    char finiDeleteDisplayMsg[40];
    char finiEndMsg[24];
    char tmpMpegDeletedMsg[24];
    char commandRejectedStateFmt[40];
    char currentStateFmt[24];
    char padOpenMsg[16];
    char padOpenFailedFmt[32];
    char renderLoopMsg[16];
    char playReturnMsg[16];
    char bufferAllocFailedFmt[48];
    char voBufDataLabel[16];
    char voBufTagLabel[16];
    char viBufTagLabel[16];
    char mpegWorkLabel[16];
    char defStackLabel[16];
    char audioBuffLabel[16];
    char viBufDataLabel[16];
    char videoDecStackLabel[16];
    char timeStampLabel[16];
    char bufferAllocateFmt[32];
    char bufferDeallocateMsg[32];
    char playLoopMsg[16];
    char loop1Fmt[16];
    char playLoopCdvdStartFailedMsg[32];
    char loop2Fmt[16];
    char loop3Fmt[16];
    char loop5Fmt[16];
    char loop6Fmt[16];
    char loop7Fmt[16];
    char changeRequestFailedMsg[24];
    char loop8Fmt[16];
    char fileChangedFmt[24];
    char loop9Fmt[16];
    char loop10Fmt[16];
    char playOnceMsg[16];
    char playOnceCdvdStartFailedMsg[32];
    char mpegMainThreadExitMsg[24];
    char defaultThreadAssertExpr[32];
    char defaultThreadIdFmt[24];
    char decoderThreadIdFmt[24];
    char videoEndMsg[16];
    char killRequestAbortDecoderMsg[40];
    char stReadEntryMsg[16];
    char stReadResultFmt[24];
    char cdStReadErrorFmt[32];
    char getSizeFmt[16];
    char displayMpegRttiName[16];
} TmpMpegStrings;

const TmpMpegStrings g_tmpMpegStrings __attribute__((section(".rodata"), aligned(8))) = {
    "bit stream file \"%s\" %d byte\n",
    "tmpmpeg.cxx",
    "video only\n",
    "with audio\n",
    "tmpMpeg::fini start\n",
    "fini state=%d\n",
    "tmpMpeg::fini waiting main thread exiting.\n",
    "tmpMpeg::fini delete semaphore.\n",
    "tmpMpeg::fini freeing big buffer.\n",
    "tmpMpeg::fini delete CDVD staff.\n",
    "tmpMpeg::fini delete Display staff.\n",
    "tmpMpeg::fini end\n",
    "tmpMpeg deleted\n",
    "command rejected. current state=%d\n",
    "current state=%d\n",
    "pad open\n",
    "pad open failed errcnt=%d\n",
    "render loop\n",
    "play return\n",
    "buffer_alloc: can't allocate memory. (%dbyte)\n",
    "voBufData",
    "voBufTag",
    "viBufTag",
    "mpegWork",
    "defStack",
    "audioBuff",
    "viBufData",
    "videoDecStack",
    "timeStamp",
    "buffer_allocate: 0x%08x+%#x\n",
    "buffer_deallocate: free\n",
    "play loop\n",
    "loop1 %d\n",
    "movie: cdvd start failed.\n",
    "loop2 %d\n",
    "loop3 %d\n",
    "loop5 %d\n",
    "loop6 %d\n",
    "loop7 %d\n",
    "change request failed.\n",
    "loop8 %d\n",
    "file changed to %s\n",
    "loop9 %d\n",
    "loop10 %d\n",
    "play once\n",
    "movie: cdvd start failed\n",
    "mpeg main thread die\n",
    "__defaultTh == GetThreadId()",
    "default thread id=%d\n",
    "decoder thread id=%d\n",
    "video end\n",
    "kill request. aborting decoder...\n",
    "StRead\t<=\n",
    "StRead\t=> %d block(%d)\n",
    "WARNING: sceCdStRead error(%d)",
    "getsize=%d\n",
    "11displayMpeg"
};

__asm__(".globl kFmtMovieFile\nkFmtMovieFile = g_tmpMpegStrings + 0\n");
__asm__(".globl kFileTmpmpeg\nkFileTmpmpeg = g_tmpMpegStrings + 32\n");
__asm__(".globl kMsgMovieVideoOnly\nkMsgMovieVideoOnly = g_tmpMpegStrings + 48\n");
__asm__(".globl kMsgMovieWithAudio\nkMsgMovieWithAudio = g_tmpMpegStrings + 64\n");
__asm__(".globl kMsgFiniStart\nkMsgFiniStart = g_tmpMpegStrings + 80\n");
__asm__(".globl kFmtFiniState\nkFmtFiniState = g_tmpMpegStrings + 104\n");
__asm__(".globl kMsgFiniWaitingMainThread\nkMsgFiniWaitingMainThread = g_tmpMpegStrings + 120\n");
__asm__(".globl kMsgFiniDeleteSemaphore\nkMsgFiniDeleteSemaphore = g_tmpMpegStrings + 168\n");
__asm__(".globl kMsgFiniFreeBuffer\nkMsgFiniFreeBuffer = g_tmpMpegStrings + 208\n");
__asm__(".globl kMsgFiniDeleteCdvd\nkMsgFiniDeleteCdvd = g_tmpMpegStrings + 248\n");
__asm__(".globl kMsgFiniDeleteDisplay\nkMsgFiniDeleteDisplay = g_tmpMpegStrings + 288\n");
__asm__(".globl kMsgFiniEnd\nkMsgFiniEnd = g_tmpMpegStrings + 328\n");
__asm__(".globl kMsgMovieDeleted\nkMsgMovieDeleted = g_tmpMpegStrings + 352\n");
__asm__(".globl kFmtMovieCommandRejected\nkFmtMovieCommandRejected = g_tmpMpegStrings + 376\n");
__asm__(".globl kFmtMovieCurrentState\nkFmtMovieCurrentState = g_tmpMpegStrings + 416\n");
__asm__(".globl kMsgMoviePadOpen\nkMsgMoviePadOpen = g_tmpMpegStrings + 440\n");
__asm__(".globl kFmtMoviePadOpenFailed\nkFmtMoviePadOpenFailed = g_tmpMpegStrings + 456\n");
__asm__(".globl kMsgMovieRenderLoop\nkMsgMovieRenderLoop = g_tmpMpegStrings + 488\n");
__asm__(".globl kMsgMoviePlayReturn\nkMsgMoviePlayReturn = g_tmpMpegStrings + 504\n");
__asm__(".globl kFmtBufferAllocFailed\nkFmtBufferAllocFailed = g_tmpMpegStrings + 520\n");
__asm__(".globl kExprVoBufData\nkExprVoBufData = g_tmpMpegStrings + 568\n");
__asm__(".globl kExprVoBufTag\nkExprVoBufTag = g_tmpMpegStrings + 584\n");
__asm__(".globl kExprViBufTag\nkExprViBufTag = g_tmpMpegStrings + 600\n");
__asm__(".globl kExprMpegWork\nkExprMpegWork = g_tmpMpegStrings + 616\n");
__asm__(".globl kExprDefStack\nkExprDefStack = g_tmpMpegStrings + 632\n");
__asm__(".globl kExprAudioBuff\nkExprAudioBuff = g_tmpMpegStrings + 648\n");
__asm__(".globl kExprViBufData\nkExprViBufData = g_tmpMpegStrings + 664\n");
__asm__(".globl kExprVideoDecStack\nkExprVideoDecStack = g_tmpMpegStrings + 680\n");
__asm__(".globl kExprTimeStamp\nkExprTimeStamp = g_tmpMpegStrings + 696\n");
__asm__(".globl kFmtBufferAllocated\nkFmtBufferAllocated = g_tmpMpegStrings + 712\n");
__asm__(".globl kMsgBufferFreed\nkMsgBufferFreed = g_tmpMpegStrings + 744\n");
__asm__(".globl kMsgPlayLoop\nkMsgPlayLoop = g_tmpMpegStrings + 776\n");
__asm__(".globl kFmtLoop1\nkFmtLoop1 = g_tmpMpegStrings + 792\n");
__asm__(".globl kMsgLoopStartFailed\nkMsgLoopStartFailed = g_tmpMpegStrings + 808\n");
__asm__(".globl kFmtLoop2\nkFmtLoop2 = g_tmpMpegStrings + 840\n");
__asm__(".globl kFmtLoop3\nkFmtLoop3 = g_tmpMpegStrings + 856\n");
__asm__(".globl kFmtLoop5\nkFmtLoop5 = g_tmpMpegStrings + 872\n");
__asm__(".globl kFmtLoop6\nkFmtLoop6 = g_tmpMpegStrings + 888\n");
__asm__(".globl kFmtLoop7\nkFmtLoop7 = g_tmpMpegStrings + 904\n");
__asm__(".globl kMsgChangeRequestFailed\nkMsgChangeRequestFailed = g_tmpMpegStrings + 920\n");
__asm__(".globl kFmtLoop8\nkFmtLoop8 = g_tmpMpegStrings + 944\n");
__asm__(".globl kFmtFileChanged\nkFmtFileChanged = g_tmpMpegStrings + 960\n");
__asm__(".globl kFmtLoop9\nkFmtLoop9 = g_tmpMpegStrings + 984\n");
__asm__(".globl kFmtLoop10\nkFmtLoop10 = g_tmpMpegStrings + 1000\n");
__asm__(".globl kMsgPlayOnce\nkMsgPlayOnce = g_tmpMpegStrings + 1016\n");
__asm__(".globl kMsgOnceStartFailed\nkMsgOnceStartFailed = g_tmpMpegStrings + 1032\n");
__asm__(".globl kMsgMainThreadExit\nkMsgMainThreadExit = g_tmpMpegStrings + 1064\n");
__asm__(".globl kExprDefaultThread\nkExprDefaultThread = g_tmpMpegStrings + 1088\n");
__asm__(".globl kFmtDefaultThreadId\nkFmtDefaultThreadId = g_tmpMpegStrings + 1120\n");
__asm__(".globl kFmtDecoderThreadId\nkFmtDecoderThreadId = g_tmpMpegStrings + 1144\n");
__asm__(".globl kMsgVideoEnd\nkMsgVideoEnd = g_tmpMpegStrings + 1168\n");
__asm__(".globl kMsgKillRequest\nkMsgKillRequest = g_tmpMpegStrings + 1184\n");
__asm__(".globl kMsgStreamReadEnter\nkMsgStreamReadEnter = g_tmpMpegStrings + 1224\n");
__asm__(".globl kFmtStreamReadExit\nkFmtStreamReadExit = g_tmpMpegStrings + 1240\n");
__asm__(".globl kFmtStreamReadError\nkFmtStreamReadError = g_tmpMpegStrings + 1264\n");
__asm__(".globl kFmtGetSize\nkFmtGetSize = g_tmpMpegStrings + 1296\n");
