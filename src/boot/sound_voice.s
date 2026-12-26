/* The part of the sound driver that finds a voice and changes it.
 *
 * This is the assembly code of Gran Turismo 2 for a longer record: a voice has 44 bytes instead
 * of 40, see struct SoundVoice. It still fills the load delay slots that the PlayStation's CPU
 * had, and multiplies in $at.
 *
 * Each routine locks a voice before it looks at it. The search passes over a voice that is
 * locked, updateSoundVoices over one that is being changed.
 *
 * A routine that takes a handle does nothing if the handle is negative or if its voice belongs
 * to another handle by now. */

	.text
	.set	noreorder
	.set	noat
	.set	nomacro

/* int allocateSoundVoice(int priority)
 * Returns the index of a voice, which stays locked, or -1. The search starts behind the voice
 * that was taken last. If none is free, it takes one away whose sound isn't more important than
 * the new one: among voices of the same priority one that makes no sound, or else the oldest.
 * Between two priorities it takes the voice that it finds later, whichever is more important.
 * The handle of a voice that is taken away becomes -1. */
	.globl	allocateSoundVoice
	.ent	allocateSoundVoice
allocateSoundVoice:
	lui	$7, %hi(g_soundVoiceState)
	addiu	$7, $7, %lo(g_soundVoiceState)
	lb	$2, 0($7)
	addiu	$6, $0, 23
	sll	$1, $2, 2
	addu	$3, $1, $2
	sll	$3, $3, 3
	addu	$3, $3, $1
	addu	$3, $3, $7
	addiu	$3, $3, 8
	daddu	$5, $6, $0
.L_scan_free_voice:
	bne	$2, $6, .L_check_idle
	addiu	$3, $3, 44
	addiu	$3, $7, 8
	nor	$2, $0, $0
.L_check_idle:
	lbu	$12, 4($3)
	lbu	$13, 0($3)
	bne	$12, $0, .L_next_free_voice
	addiu	$2, $2, 1
	bne	$13, $0, .L_next_free_voice
	ori	$12, $0, 0x1
	sb	$12, 4($3)
	lbu	$13, 0($3)
	nop
	bne	$13, $0, .L_release_idle_lock
	nop
.L_claim_voice:
	sb	$4, 3($3)
	jr	$31
	sb	$2, 0($7)
.L_release_idle_lock:
	sb	$0, 4($3)
.L_next_free_voice:
	bne	$5, $0, .L_scan_free_voice
	addiu	$5, $5, -1
	xor	$10, $10, $10
	addiu	$5, $0, 23
.L_scan_stealable:
	bne	$2, $6, .L_check_candidate
	addiu	$3, $3, 44
	addiu	$3, $7, 8
	nor	$2, $0, $0
.L_check_candidate:
	lbu	$12, 4($3)
	addiu	$2, $2, 1
	bne	$12, $0, .L_next_candidate
	ori	$13, $0, 0x1
	sb	$13, 4($3)
	lw	$12, 0($3)
	ori	$14, $0, 0x1
	andi	$13, $12, 0xff
	beq	$13, $0, .L_claim_voice
	srl	$15, $12, 16
	bne	$13, $14, .L_reject_candidate
	srl	$14, $12, 24
	sltu	$1, $14, $4
	bne	$1, $0, .L_reject_candidate
	andi	$15, $15, 0xff
	bne	$15, $0, .L_compare_candidate
	lw	$8, 28($3)
	lbu	$15, 6($3)
.L_compare_candidate:
	beq	$10, $0, .L_remember_candidate
	nop
	bne	$14, $25, .L_release_previous
	slt	$12, $15, $24
	bne	$12, $0, .L_release_previous
	sltu	$12, $11, $8
	beq	$12, $0, .L_reject_candidate
	nop
.L_release_previous:
	sb	$0, 4($10)
.L_remember_candidate:
	daddu	$9, $2, $0
	daddu	$10, $3, $0
	daddu	$11, $8, $0
	daddu	$24, $15, $0
	beq	$0, $0, .L_next_candidate
	daddu	$25, $14, $0
.L_reject_candidate:
	sb	$0, 4($3)
.L_next_candidate:
	bne	$5, $0, .L_scan_stealable
	addiu	$5, $5, -1
	bne	$10, $0, .L_detach_owner
	daddu	$2, $9, $0
	jr	$31
	nor	$2, $0, $0
.L_detach_owner:
	lw	$12, 24($10)
	nor	$13, $0, $0
	beq	$12, $0, .L_mark_stolen
	lui	$14, 0x100
	sw	$0, 24($10)
	sb	$13, 0($12)
.L_mark_stolen:
	ori	$14, $14, 0x1
	sw	$14, 4($10)
	jr	$31
	sb	$2, 0($7)
	.end	allocateSoundVoice

/* void detachVoiceHandle(signed char *handle)
 * The voice plays on without a handle, and the handle becomes -1. */
	.globl	detachVoiceHandle
	.ent	detachVoiceHandle
detachVoiceHandle:
	lb	$2, 0($4)
	lui	$3, %hi(g_soundVoiceState+8)
	bltz	$2, .L_no_owner
	addiu	$3, $3, %lo(g_soundVoiceState+8)
	sll	$1, $2, 2
	addu	$2, $1, $2
	sll	$2, $2, 3
	addu	$2, $2, $1
	addu	$2, $2, $3
	addiu	$12, $0, 1
	lbu	$3, 4($2)
	sb	$12, 4($2)
	lw	$12, 24($2)
	nop
	bne	$12, $4, .L_detach_unlock
	nor	$12, $0, $0
	sb	$12, 0($4)
	sw	$0, 24($2)
.L_detach_unlock:
	jr	$31
	sb	$3, 4($2)
.L_no_owner:
	jr	$31
	nop
	.end	detachVoiceHandle

/* void stopSoundVoice(signed char *handle)
 * The sound stops at the next update. */
	.globl	stopSoundVoice
	.ent	stopSoundVoice
stopSoundVoice:
	lb	$2, 0($4)
	lui	$3, %hi(g_soundVoiceState+8)
	bltz	$2, .L_no_stop_handle
	addiu	$3, $3, %lo(g_soundVoiceState+8)
	sll	$1, $2, 2
	addu	$2, $1, $2
	sll	$2, $2, 3
	addu	$2, $2, $1
	addu	$2, $2, $3
	addiu	$12, $0, 1
	lbu	$3, 4($2)
	sb	$12, 4($2)
	lw	$12, 24($2)
	ori	$13, $0, 0x100
	bne	$12, $4, .L_stop_unlock
	nop
	sh	$13, 6($2)
.L_stop_unlock:
	jr	$31
	sb	$3, 4($2)
.L_no_stop_handle:
	jr	$31
	nop
	.end	stopSoundVoice

/* void startSoundVoice(int index, const struct SoundVoiceParams *params)
 * Starts a sound on a voice from allocateSoundVoice and unlocks the voice. */
	.globl	startSoundVoice
	.ent	startSoundVoice
startSoundVoice:
	lui	$6, %hi(g_soundVoiceState)
	addiu	$6, $6, %lo(g_soundVoiceState)
	addiu	$12, $6, 8
	sll	$1, $4, 2
	addu	$4, $1, $4
	sll	$4, $4, 3
	addu	$4, $4, $1
	addu	$4, $4, $12
	addiu	$12, $0, 2
	sb	$12, 4($4)
	lhu	$12, 16($5)
	lhu	$13, 6($6)
	sb	$0, 1($4)
	multu	$12, $13
	sw	$0, 28($4)
	sw	$0, 36($4)
	lw	$12, 0($5)
	lw	$13, 4($5)
	lw	$9, 8($5)
	lw	$14, 12($5)
	mflo	$15
	lb	$8, 19($5)
	sw	$12, 8($4)
	sw	$13, 12($4)
	sw	$9, 16($4)
	sw	$14, 20($4)
	sw	$15, 32($4)
	andi	$12, $8, 0x1
	sb	$12, 40($4)
	addiu	$12, $0, 1
	sb	$12, 2($6)
	lui	$12, 0x1
	ori	$12, $12, 0x700
	jr	$31
	sw	$12, 4($4)
	.end	startSoundVoice

/* void setVoicePitch(signed char *handle, unsigned short pitch) */
	.globl	setVoicePitch
	.ent	setVoicePitch
setVoicePitch:
	lb	$2, 0($4)
	lui	$3, %hi(g_soundVoiceState+8)
	bltz	$2, .L_no_pitch_handle
	addiu	$3, $3, %lo(g_soundVoiceState+8)
	sll	$1, $2, 2
	addu	$2, $1, $2
	sll	$2, $2, 3
	addu	$2, $2, $1
	addu	$2, $2, $3
	addiu	$12, $0, 1
	lbu	$3, 4($2)
	sb	$12, 4($2)
	lw	$12, 24($2)
	nop
	bne	$12, $4, .L_pitch_unlock
	ori	$13, $0, 0x2
	sb	$13, 4($2)
	lbu	$13, 5($2)
	sh	$5, 12($2)
	ori	$13, $13, 0x1
	sb	$13, 5($2)
.L_pitch_unlock:
	jr	$31
	sb	$3, 4($2)
.L_no_pitch_handle:
	jr	$31
	nop
	.end	setVoicePitch

/* void setVoicePriority(signed char *handle, unsigned char priority) */
	.globl	setVoicePriority
	.ent	setVoicePriority
setVoicePriority:
	lb	$2, 0($4)
	lui	$7, %hi(g_soundVoiceState)
	bltz	$2, .L_no_priority_handle
	addiu	$7, $7, %lo(g_soundVoiceState)
	addiu	$3, $7, 8
	sll	$1, $2, 2
	addu	$2, $1, $2
	sll	$2, $2, 3
	addu	$2, $2, $1
	addu	$2, $2, $3
	addiu	$12, $0, 1
	lbu	$3, 4($2)
	sb	$12, 4($2)
	lw	$12, 24($2)
	nop
	bne	$12, $4, .L_priority_unlock
	nop
	sb	$5, 3($2)
.L_priority_unlock:
	jr	$31
	sb	$3, 4($2)
.L_no_priority_handle:
	jr	$31
	nop
	.end	setVoicePriority

/* void setVoiceVolume(signed char *handle, const union SoundVolume *volume) */
	.globl	setVoiceVolume
	.ent	setVoiceVolume
setVoiceVolume:
	lb	$2, 0($4)
	lui	$3, %hi(g_soundVoiceState+8)
	bltz	$2, .L_no_volume_handle
	addiu	$3, $3, %lo(g_soundVoiceState+8)
	sll	$1, $2, 2
	addu	$2, $1, $2
	sll	$2, $2, 3
	addu	$2, $2, $1
	addu	$2, $2, $3
	addiu	$12, $0, 1
	lbu	$3, 4($2)
	sb	$12, 4($2)
	lw	$12, 24($2)
	addiu	$13, $0, 2
	bne	$12, $4, .L_volume_unlock
	lw	$5, 0($5)
	sb	$13, 4($2)
	lbu	$13, 5($2)
	sw	$5, 8($2)
	ori	$13, $13, 0x2
	sb	$13, 5($2)
.L_volume_unlock:
	jr	$31
	sb	$3, 4($2)
.L_no_volume_handle:
	jr	$31
	nop
	.end	setVoiceVolume
