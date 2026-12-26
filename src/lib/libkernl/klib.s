/* The system calls of the kernel. Each one puts its number into $v1. The names with an i in
   front are for interrupt handlers; their numbers are negative. */

	.text
	.set	noreorder
	.p2align 6

.globl	RFU000_FullReset
	.ent	RFU000_FullReset
RFU000_FullReset:
	addiu	$3,$0,0
	syscall
	jr	$31
	nop
	.end	RFU000_FullReset

	

.globl	ResetEE
	.ent	ResetEE
ResetEE:
	addiu	$3,$0,1
	syscall
	jr	$31
	nop
	.end	ResetEE

	

	.globl	SetGsCrt
	.ent	SetGsCrt
SetGsCrt:
	addiu	$3,$0,2
	syscall
	jr	$31
	nop
	.end	SetGsCrt

	

.globl	RFU003
	.ent	RFU003
RFU003:
	addiu	$3,$0,3
	syscall
	jr	$31
	nop
	.end	RFU003

	

.globl	Exit
	.ent	Exit
Exit:
	addiu	$3,$0,4
	syscall
	jr	$31
	nop
	.end	Exit

	

.globl	RFU005
	.ent	RFU005
RFU005:
	addiu	$3,$0,5
	syscall
	jr	$31
	nop
	.end	RFU005

	

.globl	LoadExecPS2
	.ent	LoadExecPS2
LoadExecPS2:
	addiu	$3,$0,6
	syscall
	jr	$31
	nop
	.end	LoadExecPS2

	

.globl	ExecPS2
	.ent	ExecPS2
ExecPS2:
	addiu	$3,$0,7
	syscall
	jr	$31
	nop
	.end	ExecPS2

	

.globl	RFU008
	.ent	RFU008
RFU008:
	addiu	$3,$0,8
	syscall
	jr	$31
	nop
	.end	RFU008

	

.globl	RFU009
	.ent	RFU009
RFU009:
	addiu	$3,$0,9
	syscall
	jr	$31
	nop
	.end	RFU009

	

.globl	AddSbusIntcHandler
	.ent	AddSbusIntcHandler
AddSbusIntcHandler:
	addiu	$3,$0,10
	syscall
	jr	$31
	nop
	.end	AddSbusIntcHandler

	

.globl	RemoveSbusIntcHandler
	.ent	RemoveSbusIntcHandler
RemoveSbusIntcHandler:
	addiu	$3,$0,11
	syscall
	jr	$31
	nop
	.end	RemoveSbusIntcHandler

	

.globl	Interrupt2Iop
	.ent	Interrupt2Iop
Interrupt2Iop:
	addiu	$3,$0,12
	syscall
	jr	$31
	nop
	.end	Interrupt2Iop

	

.globl	SetVTLBRefillHandler
	.ent	SetVTLBRefillHandler
SetVTLBRefillHandler:
	addiu	$3,$0,13
	syscall
	jr	$31
	nop
	.end	SetVTLBRefillHandler

	

.globl	SetVCommonHandler
	.ent	SetVCommonHandler
SetVCommonHandler:
	addiu	$3,$0,14
	syscall
	jr	$31
	nop
	.end	SetVCommonHandler

	

.globl	SetVInterruptHandler
	.ent	SetVInterruptHandler
SetVInterruptHandler:
	addiu	$3,$0,15
	syscall
	jr	$31
	nop
	.end	SetVInterruptHandler

	

.globl	AddIntcHandler
	.ent	AddIntcHandler
AddIntcHandler:
	addiu	$3,$0,16
	syscall
	jr	$31
	nop
	.end	AddIntcHandler

	

.globl	RemoveIntcHandler
	.ent	RemoveIntcHandler
RemoveIntcHandler:
	addiu	$3,$0,17
	syscall
	jr	$31
	nop
	.end	RemoveIntcHandler

	

.globl	AddDmacHandler
	.ent	AddDmacHandler
AddDmacHandler:
	addiu	$3,$0,18
	syscall
	jr	$31
	nop
	.end	AddDmacHandler

	

.globl	RemoveDmacHandler
	.ent	RemoveDmacHandler
RemoveDmacHandler:
	addiu	$3,$0,19
	syscall
	jr	$31
	nop
	.end	RemoveDmacHandler

	

.globl	_EnableIntc
	.ent	_EnableIntc
_EnableIntc:
	addiu	$3,$0,20
	syscall
	jr	$31
	nop
	.end	_EnableIntc

	

.globl	_DisableIntc
	.ent	_DisableIntc
_DisableIntc:
	addiu	$3,$0,21
	syscall
	jr	$31
	nop
	.end	_DisableIntc

	

.globl	_EnableDmac
	.ent	_EnableDmac
_EnableDmac:
	addiu	$3,$0,22
	syscall
	jr	$31
	nop
	.end	_EnableDmac

	

.globl	_DisableDmac
	.ent	_DisableDmac
_DisableDmac:
	addiu	$3,$0,23
	syscall
	jr	$31
	nop
	.end	_DisableDmac

	

.globl	_SetAlarm
	.ent	_SetAlarm
_SetAlarm:
	addiu	$3,$0,24
	syscall
	jr	$31
	nop
	.end	_SetAlarm

	

.globl	_ReleaseAlarm
	.ent	_ReleaseAlarm
_ReleaseAlarm:
	addiu	$3,$0,25
	syscall
	jr	$31
	nop
	.end	_ReleaseAlarm

	

.globl	_iEnableIntc
	.ent	_iEnableIntc
_iEnableIntc:
	addiu	$3,$0,-26
	syscall
	jr	$31
	nop
	.end	_iEnableIntc

	

.globl	_iDisableIntc
	.ent	_iDisableIntc
_iDisableIntc:
	addiu	$3,$0,-27
	syscall
	jr	$31
	nop
	.end	_iDisableIntc

	

.globl	_iEnableDmac
	.ent	_iEnableDmac
_iEnableDmac:
	addiu	$3,$0,-28
	syscall
	jr	$31
	nop
	.end	_iEnableDmac

	

.globl	_iDisableDmac
	.ent	_iDisableDmac
_iDisableDmac:
	addiu	$3,$0,-29
	syscall
	jr	$31
	nop
	.end	_iDisableDmac

	

.globl	_iSetAlarm
	.ent	_iSetAlarm
_iSetAlarm:
	addiu	$3,$0,-30
	syscall
	jr	$31
	nop
	.end	_iSetAlarm

	

.globl	_iReleaseAlarm
	.ent	_iReleaseAlarm
_iReleaseAlarm:
	addiu	$3,$0,-31
	syscall
	jr	$31
	nop
	.end	_iReleaseAlarm

	

.globl	CreateThread
	.ent	CreateThread
CreateThread:
	addiu	$3,$0,32
	syscall
	jr	$31
	nop
	.end	CreateThread

	

.globl	DeleteThread
	.ent	DeleteThread
DeleteThread:
	addiu	$3,$0,33
	syscall
	jr	$31
	nop
	.end	DeleteThread

	

.globl	StartThread
	.ent	StartThread
StartThread:
	addiu	$3,$0,34
	syscall
	jr	$31
	nop
	.end	StartThread

	

.globl	ExitThread
	.ent	ExitThread
ExitThread:
	addiu	$3,$0,35
	syscall
	jr	$31
	nop
	.end	ExitThread

	

.globl	ExitDeleteThread
	.ent	ExitDeleteThread
ExitDeleteThread:
	addiu	$3,$0,36
	syscall
	jr	$31
	nop
	.end	ExitDeleteThread

	

.globl	TerminateThread
	.ent	TerminateThread
TerminateThread:
	addiu	$3,$0,37
	syscall
	jr	$31
	nop
	.end	TerminateThread

	

.globl	iTerminateThread
	.ent	iTerminateThread
iTerminateThread:
	addiu	$3,$0,-38
	syscall
	jr	$31
	nop
	.end	iTerminateThread

	

.globl	DisableDispatchThread
	.ent	DisableDispatchThread
DisableDispatchThread:
	addiu	$3,$0,39
	syscall
	jr	$31
	nop
	.end	DisableDispatchThread

	

.globl	EnableDispatchThread
	.ent	EnableDispatchThread
EnableDispatchThread:
	addiu	$3,$0,40
	syscall
	jr	$31
	nop
	.end	EnableDispatchThread

	

.globl	ChangeThreadPriority
	.ent	ChangeThreadPriority
ChangeThreadPriority:
	addiu	$3,$0,41
	syscall
	jr	$31
	nop
	.end	ChangeThreadPriority

	

.globl	iChangeThreadPriority
	.ent	iChangeThreadPriority
iChangeThreadPriority:
	addiu	$3,$0,-42
	syscall
	jr	$31
	nop
	.end	iChangeThreadPriority

	

.globl	RotateThreadReadyQueue
	.ent	RotateThreadReadyQueue
RotateThreadReadyQueue:
	addiu	$3,$0,43
	syscall
	jr	$31
	nop
	.end	RotateThreadReadyQueue

	

.globl	_iRotateThreadReadyQueue
	.ent	_iRotateThreadReadyQueue
_iRotateThreadReadyQueue:
	addiu	$3,$0,-44
	syscall
	jr	$31
	nop
	.end	_iRotateThreadReadyQueue

	

.globl	ReleaseWaitThread
	.ent	ReleaseWaitThread
ReleaseWaitThread:
	addiu	$3,$0,45
	syscall
	jr	$31
	nop
	.end	ReleaseWaitThread

	

.globl	iReleaseWaitThread
	.ent	iReleaseWaitThread
iReleaseWaitThread:
	addiu	$3,$0,-46
	syscall
	jr	$31
	nop
	.end	iReleaseWaitThread

	

.globl	GetThreadId
	.ent	GetThreadId
GetThreadId:
	addiu	$3,$0,47
	syscall
	jr	$31
	nop
	.end	GetThreadId

	

.globl	ReferThreadStatus
	.ent	ReferThreadStatus
ReferThreadStatus:
	addiu	$3,$0,48
	syscall
	jr	$31
	nop
	.end	ReferThreadStatus

	

.globl	iReferThreadStatus
	.ent	iReferThreadStatus
iReferThreadStatus:
	addiu	$3,$0,-49
	syscall
	jr	$31
	nop
	.end	iReferThreadStatus

	

.globl	SleepThread
	.ent	SleepThread
SleepThread:
	addiu	$3,$0,50
	syscall
	jr	$31
	nop
	.end	SleepThread

	

.globl	WakeupThread
	.ent	WakeupThread
WakeupThread:
	addiu	$3,$0,51
	syscall
	jr	$31
	nop
	.end	WakeupThread

	

.globl	iWakeupThread
	.ent	iWakeupThread
iWakeupThread:
	addiu	$3,$0,-52
	syscall
	jr	$31
	nop
	.end	iWakeupThread

	

.globl	CancelWakeupThread
	.ent	CancelWakeupThread
CancelWakeupThread:
	addiu	$3,$0,53
	syscall
	jr	$31
	nop
	.end	CancelWakeupThread

	

.globl	iCancelWakeupThread
	.ent	iCancelWakeupThread
iCancelWakeupThread:
	addiu	$3,$0,-54
	syscall
	jr	$31
	nop
	.end	iCancelWakeupThread

	

.globl	SuspendThread
	.ent	SuspendThread
SuspendThread:
	addiu	$3,$0,55
	syscall
	jr	$31
	nop
	.end	SuspendThread

	

.globl	iSuspendThread
	.ent	iSuspendThread
iSuspendThread:
	addiu	$3,$0,-56
	syscall
	jr	$31
	nop
	.end	iSuspendThread

	

.globl	ResumeThread
	.ent	ResumeThread
ResumeThread:
	addiu	$3,$0,57
	syscall
	jr	$31
	nop
	.end	ResumeThread

	

.globl	iResumeThread
	.ent	iResumeThread
iResumeThread:
	addiu	$3,$0,-58
	syscall
	jr	$31
	nop
	.end	iResumeThread

	

.globl	JoinThread
	.ent	JoinThread
JoinThread:
	addiu	$3,$0,59
	syscall
	jr	$31
	nop
	.end	JoinThread

	

.globl	RFU060
	.ent	RFU060
RFU060:
	addiu	$3,$0,60
	syscall
	jr	$31
	nop
	.end	RFU060

	

.globl	RFU061
	.ent	RFU061
RFU061:
	addiu	$3,$0,61
	syscall
	jr	$31
	nop
	.end	RFU061

	

.globl	EndOfHeap
	.ent	EndOfHeap
EndOfHeap:
	addiu	$3,$0,62
	syscall
	jr	$31
	nop
	.end	EndOfHeap

	

.globl	RFU063
	.ent	RFU063
RFU063:
	addiu	$3,$0,63
	syscall
	jr	$31
	nop
	.end	RFU063

	

.globl	CreateSema
	.ent	CreateSema
CreateSema:
	addiu	$3,$0,64
	syscall
	jr	$31
	nop
	.end	CreateSema

	

.globl	DeleteSema
	.ent	DeleteSema
DeleteSema:
	addiu	$3,$0,65
	syscall
	jr	$31
	nop
	.end	DeleteSema

	

.globl	SignalSema
	.ent	SignalSema
SignalSema:
	addiu	$3,$0,66
	syscall
	jr	$31
	nop
	.end	SignalSema

	

.globl	iSignalSema
	.ent	iSignalSema
iSignalSema:
	addiu	$3,$0,-67
	syscall
	jr	$31
	nop
	.end	iSignalSema

	

.globl	WaitSema
	.ent	WaitSema
WaitSema:
	addiu	$3,$0,68
	syscall
	jr	$31
	nop
	.end	WaitSema

	

.globl	PollSema
	.ent	PollSema
PollSema:
	addiu	$3,$0,69
	syscall
	jr	$31
	nop
	.end	PollSema

	

.globl	iPollSema
	.ent	iPollSema
iPollSema:
	addiu	$3,$0,-70
	syscall
	jr	$31
	nop
	.end	iPollSema

	

.globl	ReferSemaStatus
	.ent	ReferSemaStatus
ReferSemaStatus:
	addiu	$3,$0,71
	syscall
	jr	$31
	nop
	.end	ReferSemaStatus

	

.globl	iReferSemaStatus
	.ent	iReferSemaStatus
iReferSemaStatus:
	addiu	$3,$0,-72
	syscall
	jr	$31
	nop
	.end	iReferSemaStatus

	

.globl	RFU073
	.ent	RFU073
RFU073:
	addiu	$3,$0,73
	syscall
	jr	$31
	nop
	.end	RFU073

	

.globl	SetOsdConfigParam
	.ent	SetOsdConfigParam
SetOsdConfigParam:
	addiu	$3,$0,74
	syscall
	jr	$31
	nop
	.end	SetOsdConfigParam

	

.globl	GetOsdConfigParam
	.ent	GetOsdConfigParam
GetOsdConfigParam:
	addiu	$3,$0,75
	syscall
	jr	$31
	nop
	.end	GetOsdConfigParam

	

.globl	GetGsHParam
	.ent	GetGsHParam
GetGsHParam:
	addiu	$3,$0,76
	syscall
	jr	$31
	nop
	.end	GetGsHParam

	

.globl	GetGsVParam
	.ent	GetGsVParam
GetGsVParam:
	addiu	$3,$0,77
	syscall
	jr	$31
	nop
	.end	GetGsVParam

	

.globl	SetGsHParam
	.ent	SetGsHParam
SetGsHParam:
	addiu	$3,$0,78
	syscall
	jr	$31
	nop
	.end	SetGsHParam

	

.globl	SetGsVParam
	.ent	SetGsVParam
SetGsVParam:
	addiu	$3,$0,79
	syscall
	jr	$31
	nop
	.end	SetGsVParam

	

.globl	RFU080_CreateEventFlag
	.ent	RFU080_CreateEventFlag
RFU080_CreateEventFlag:
	addiu	$3,$0,80
	syscall
	jr	$31
	nop
	.end	RFU080_CreateEventFlag

	

.globl	RFU081_DeleteEventFlag
	.ent	RFU081_DeleteEventFlag
RFU081_DeleteEventFlag:
	addiu	$3,$0,81
	syscall
	jr	$31
	nop
	.end	RFU081_DeleteEventFlag

	

.globl	RFU082_SetEventFlag
	.ent	RFU082_SetEventFlag
RFU082_SetEventFlag:
	addiu	$3,$0,82
	syscall
	jr	$31
	nop
	.end	RFU082_SetEventFlag

	

.globl	RFU083_iSetEventFlag
	.ent	RFU083_iSetEventFlag
RFU083_iSetEventFlag:
	addiu	$3,$0,-83
	syscall
	jr	$31
	nop
	.end	RFU083_iSetEventFlag

	

.globl	RFU084_ClearEventFlag
	.ent	RFU084_ClearEventFlag
RFU084_ClearEventFlag:
	addiu	$3,$0,84
	syscall
	jr	$31
	nop
	.end	RFU084_ClearEventFlag

	

.globl	iPutTLBEntry
	.ent	iPutTLBEntry
iPutTLBEntry:
	addiu	$3,$0,-85
	syscall
	jr	$31
	nop
	.end	iPutTLBEntry

	

.globl	SetTLBEntry
	.ent	SetTLBEntry
SetTLBEntry:
	addiu	$3,$0,86
	syscall
	jr	$31
	nop
	.end	SetTLBEntry

	

.globl	GetTLBEntry
	.ent	GetTLBEntry
GetTLBEntry:
	addiu	$3,$0,87
	syscall
	jr	$31
	nop
	.end	GetTLBEntry

	

.globl	iProbeTLBEntry
	.ent	iProbeTLBEntry
iProbeTLBEntry:
	addiu	$3,$0,-88
	syscall
	jr	$31
	nop
	.end	iProbeTLBEntry

	

.globl	ExpandScratchPad
	.ent	ExpandScratchPad
ExpandScratchPad:
	addiu	$3,$0,89
	syscall
	jr	$31
	nop
	.end	ExpandScratchPad

	

.globl	RFU090_iReferEventFlagStatus
	.ent	RFU090_iReferEventFlagStatus
RFU090_iReferEventFlagStatus:
	addiu	$3,$0,-90
	syscall
	jr	$31
	nop
	.end	RFU090_iReferEventFlagStatus

	

.globl	RFU091
	.ent	RFU091
RFU091:
	addiu	$3,$0,91
	syscall
	jr	$31
	nop
	.end	RFU091

	

.globl	EnableIntcHandler
	.ent	EnableIntcHandler
EnableIntcHandler:
	addiu	$3,$0,92
	syscall
	jr	$31
	nop
	.end	EnableIntcHandler

	

.globl	iEnableIntcHandler
	.ent	iEnableIntcHandler
iEnableIntcHandler:
	addiu	$3,$0,-92
	syscall
	jr	$31
	nop
	.end	iEnableIntcHandler

	

.globl	DisableIntcHandler
	.ent	DisableIntcHandler
DisableIntcHandler:
	addiu	$3,$0,93
	syscall
	jr	$31
	nop
	.end	DisableIntcHandler

	

.globl	iDisableIntcHandler
	.ent	iDisableIntcHandler
iDisableIntcHandler:
	addiu	$3,$0,-93
	syscall
	jr	$31
	nop
	.end	iDisableIntcHandler

	

.globl	EnableDmacHandler
	.ent	EnableDmacHandler
EnableDmacHandler:
	addiu	$3,$0,94
	syscall
	jr	$31
	nop
	.end	EnableDmacHandler

	

.globl	iEnableDmacHandler
	.ent	iEnableDmacHandler
iEnableDmacHandler:
	addiu	$3,$0,-94
	syscall
	jr	$31
	nop
	.end	iEnableDmacHandler

	

.globl	DisableDmacHandler
	.ent	DisableDmacHandler
DisableDmacHandler:
	addiu	$3,$0,95
	syscall
	jr	$31
	nop
	.end	DisableDmacHandler

	

.globl	iDisableDmacHandler
	.ent	iDisableDmacHandler
iDisableDmacHandler:
	addiu	$3,$0,-95
	syscall
	jr	$31
	nop
	.end	iDisableDmacHandler

	

.globl	KSeg0
	.ent	KSeg0
KSeg0:
	addiu	$3,$0,96
	syscall
	jr	$31
	nop
	.end	KSeg0

	

.globl	EnableCache
	.ent	EnableCache
EnableCache:
	addiu	$3,$0,97
	syscall
	jr	$31
	nop
	.end	EnableCache

	

.globl	DisableCache
	.ent	DisableCache
DisableCache:
	addiu	$3,$0,98
	syscall
	jr	$31
	nop
	.end	DisableCache

	

.globl	GetCop0
	.ent	GetCop0
GetCop0:
	addiu	$3,$0,99
	syscall
	jr	$31
	nop
	.end	GetCop0

	

.globl	FlushCache
	.ent	FlushCache
FlushCache:
	addiu	$3,$0,100
	syscall
	jr	$31
	nop
	.end	FlushCache

	

.globl	CpuConfig
	.ent	CpuConfig
CpuConfig:
	addiu	$3,$0,102
	syscall
	jr	$31
	nop
	.end	CpuConfig

	

.globl	iGetCop0
	.ent	iGetCop0
iGetCop0:
	addiu	$3,$0,-103
	syscall
	jr	$31
	nop
	.end	iGetCop0

	

.globl	iFlushCache
	.ent	iFlushCache
iFlushCache:
	addiu	$3,$0,-104
	syscall
	jr	$31
	nop
	.end	iFlushCache

	

.globl	iCpuConfig
	.ent	iCpuConfig
iCpuConfig:
	addiu	$3,$0,-106
	syscall
	jr	$31
	nop
	.end	iCpuConfig

	

.globl	sceSifStopDma
	.ent	sceSifStopDma
sceSifStopDma:
	addiu	$3,$0,107
	syscall
	jr	$31
	nop
	.end	sceSifStopDma

	

.globl	SetCPUTimerHandler
	.ent	SetCPUTimerHandler
SetCPUTimerHandler:
	addiu	$3,$0,108
	syscall
	jr	$31
	nop
	.end	SetCPUTimerHandler

	

.globl	SetCPUTimer
	.ent	SetCPUTimer
SetCPUTimer:
	addiu	$3,$0,109
	syscall
	jr	$31
	nop
	.end	SetCPUTimer

	

.globl	SetOsdConfigParam2
	.ent	SetOsdConfigParam2
SetOsdConfigParam2:
	addiu	$3,$0,110
	syscall
	jr	$31
	nop
	.end	SetOsdConfigParam2

	

.globl	GetOsdConfigParam2
	.ent	GetOsdConfigParam2
GetOsdConfigParam2:
	addiu	$3,$0,111
	syscall
	jr	$31
	nop
	.end	GetOsdConfigParam2

	

.globl	GsGetIMR
	.ent	GsGetIMR
GsGetIMR:
	addiu	$3,$0,112
	syscall
	jr	$31
	nop
	.end	GsGetIMR

	

.globl	iGsGetIMR
	.ent	iGsGetIMR
iGsGetIMR:
	addiu	$3,$0,-112
	syscall
	jr	$31
	nop
	.end	iGsGetIMR

	

.globl	GsPutIMR
	.ent	GsPutIMR
GsPutIMR:
	addiu	$3,$0,113
	syscall
	jr	$31
	nop
	.end	GsPutIMR

	

.globl	iGsPutIMR
	.ent	iGsPutIMR
iGsPutIMR:
	addiu	$3,$0,-113
	syscall
	jr	$31
	nop
	.end	iGsPutIMR

	

.globl	SetPgifHandler
	.ent	SetPgifHandler
SetPgifHandler:
	addiu	$3,$0,114
	syscall
	jr	$31
	nop
	.end	SetPgifHandler

	

.globl	SetVSyncFlag
	.ent	SetVSyncFlag
SetVSyncFlag:
	addiu	$3,$0,115
	syscall
	jr	$31
	nop
	.end	SetVSyncFlag

	

.globl	RFU116
	.ent	RFU116
RFU116:
	addiu	$3,$0,116
	syscall
	jr	$31
	nop
	.end	RFU116

	

.globl	print
	.ent	print
print:
	addiu	$3,$0,117
	syscall
	jr	$31
	nop
	.end	print

	

.globl	sceSifDmaStat
	.ent	sceSifDmaStat
sceSifDmaStat:
	addiu	$3,$0,118
	syscall
	jr	$31
	nop
	.end	sceSifDmaStat

	

.globl	isceSifDmaStat
	.ent	isceSifDmaStat
isceSifDmaStat:
	addiu	$3,$0,-118
	syscall
	jr	$31
	nop
	.end	isceSifDmaStat

	

.globl	sceSifSetDma
	.ent	sceSifSetDma
sceSifSetDma:
	addiu	$3,$0,119
	syscall
	jr	$31
	nop
	.end	sceSifSetDma

	

.globl	isceSifSetDma
	.ent	isceSifSetDma
isceSifSetDma:
	addiu	$3,$0,-119
	syscall
	jr	$31
	nop
	.end	isceSifSetDma

	

.globl	sceSifSetDChain
	.ent	sceSifSetDChain
sceSifSetDChain:
	addiu	$3,$0,120
	syscall
	jr	$31
	nop
	.end	sceSifSetDChain

	

.globl	isceSifSetDChain
	.ent	isceSifSetDChain
isceSifSetDChain:
	addiu	$3,$0,-120
	syscall
	jr	$31
	nop
	.end	isceSifSetDChain

	

.globl	sceSifSetReg
	.ent	sceSifSetReg
sceSifSetReg:
	addiu	$3,$0,121
	syscall
	jr	$31
	nop
	.end	sceSifSetReg

	

.globl	sceSifGetReg
	.ent	sceSifGetReg
sceSifGetReg:
	addiu	$3,$0,122
	syscall
	jr	$31
	nop
	.end	sceSifGetReg

	

.globl	ExecOSD
	.ent	ExecOSD
ExecOSD:
	addiu	$3,$0,123
	syscall
	jr	$31
	nop
	.end	ExecOSD

	

.globl	Deci2Call
	.ent	Deci2Call
Deci2Call:
	addiu	$3,$0,124
	syscall
	jr	$31
	nop
	.end	Deci2Call

.globl	PSMode
	.ent	PSMode
PSMode:
	addiu	$3,$0,125
	syscall
	jr	$31
	nop
	.end	PSMode

	

.globl	MachineType
	.ent	MachineType
MachineType:
	addiu	$3,$0,126
	syscall
	jr	$31
	nop
	.end	MachineType

	

.globl	GetMemorySize
	.ent	GetMemorySize
GetMemorySize:
	addiu	$3,$0,127
	syscall
	jr	$31
	nop
	.end	GetMemorySize

	
