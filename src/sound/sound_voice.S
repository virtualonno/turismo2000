/* Hand-written MIPS 24-voice sound allocator and voice-handle mutators.
 *
 * Empirical non-compiler invariants verified directly in PAPX_902.03 (0x00231b3c..0x00231ef8):
 * - Polyphony Digital's retail GT2000 binary retains the hand-written assembly instruction
 *   sequence and R3000A load-delay nop slots (after lbu/lw before branches) of their
 *   PlayStation GT2 sound voice driver, widened from 40 to 44 bytes per SoundVoice
 *   (computed as ((i * 4 + i) * 8) + (i * 4) using $at under .set noat).
 * - Uses nor reg, zero, zero (-1) and xor t2, t2, t2 (0) idioms with zero stack frame.
 * - Each mutator sets voice->lock = 1 before inspecting voice->handle and restores the
 *   prior lock byte in the jr ra delay slot; see struct SoundVoice in sound_driver.h. */

#include <regdef.h>

/* struct SoundVoiceState offsets */
#define SOUND_STATE_LAST_VOICE     0
#define SOUND_STATE_UPDATE_REVERB  2
#define SOUND_STATE_STEP           6
#define SOUND_STATE_VOICES         8
#define SOUND_VOICE_LAST_INDEX     23

/* struct SoundVoice offsets (44 bytes per record) */
#define SOUND_VOICE_SIZE           44
#define VOICE_STATE                0
#define VOICE_PLAYING              1
#define VOICE_PRIORITY             3
#define VOICE_LOCK                 4
#define VOICE_CHANGED              5
#define VOICE_START                6
#define VOICE_VOLUME               8
#define VOICE_PITCH                12
#define VOICE_SAMPLE_ADDR          16
#define VOICE_ENVELOPE             20
#define VOICE_HANDLE               24
#define VOICE_AGE                  28
#define VOICE_LENGTH               32
#define VOICE_POSITION             36
#define VOICE_REVERB               40

/* struct SoundVoiceParams offsets */
#define PARAMS_VOLUME              0
#define PARAMS_PITCH               4
#define PARAMS_SAMPLE_ADDR         8
#define PARAMS_ENVELOPE            12
#define PARAMS_LENGTH              16
#define PARAMS_REVERB              19

/* Voice state / lock / flag constants (matching sound_driver.h) */
#define VOICE_IN_USE_VAL           1
#define VOICE_LOCKED_VAL           1
#define VOICE_CHANGING_VAL         2
#define VOICE_CHANGED_PITCH_BIT    0x1
#define VOICE_CHANGED_VOLUME_BIT   0x2
#define VOICE_STOP_HALFWORD        0x100   /* start = 0, stop = 1 */
#define VOICE_STOLEN_LOCK_HI       0x100   /* lock = 1, stop = 1 packed at VOICE_LOCK */
#define VOICE_START_LOCK_HI        0x1     /* start = 1, changed = 7, lock = 0 at VOICE_LOCK */
#define VOICE_CHANGED_ALL_LO       0x700

	.text
	.set	noreorder
	.set	noat

/* int allocateSoundVoice(int priority)
 * Scans past lastVoice for an unlocked idle voice; if none is free, steals an unlocked
 * voice whose priority is >= the requested priority (preferring silent or oldest among
 * ties, and the later-found candidate across distinct priorities), evicting its handle. */
	.globl	allocateSoundVoice
	.ent	allocateSoundVoice
allocateSoundVoice:
	lui	a3, %hi(g_soundVoiceState)
	addiu	a3, a3, %lo(g_soundVoiceState)
	lb	v0, SOUND_STATE_LAST_VOICE(a3)
	li	a2, SOUND_VOICE_LAST_INDEX
	sll	$at, v0, 2
	addu	v1, $at, v0
	sll	v1, v1, 3
	addu	v1, v1, $at
	addu	v1, v1, a3
	addiu	v1, v1, SOUND_STATE_VOICES
	move	a1, a2
.L_scan_free_voice:
	bne	v0, a2, .L_check_idle
	addiu	v1, v1, SOUND_VOICE_SIZE
	addiu	v1, a3, SOUND_STATE_VOICES
	nor	v0, zero, zero
.L_check_idle:
	lbu	t4, VOICE_LOCK(v1)
	lbu	t5, VOICE_STATE(v1)
	bnez	t4, .L_next_free_voice
	addiu	v0, v0, 1
	bnez	t5, .L_next_free_voice
	ori	t4, zero, VOICE_LOCKED_VAL
	sb	t4, VOICE_LOCK(v1)
	lbu	t5, VOICE_STATE(v1)
	nop
	bnez	t5, .L_release_idle_lock
	nop
.L_claim_voice:
	sb	a0, VOICE_PRIORITY(v1)
	jr	ra
	sb	v0, SOUND_STATE_LAST_VOICE(a3)
.L_release_idle_lock:
	sb	zero, VOICE_LOCK(v1)
.L_next_free_voice:
	bnez	a1, .L_scan_free_voice
	addiu	a1, a1, -1
	xor	t2, t2, t2
	li	a1, SOUND_VOICE_LAST_INDEX
.L_scan_stealable:
	bne	v0, a2, .L_check_candidate
	addiu	v1, v1, SOUND_VOICE_SIZE
	addiu	v1, a3, SOUND_STATE_VOICES
	nor	v0, zero, zero
.L_check_candidate:
	lbu	t4, VOICE_LOCK(v1)
	addiu	v0, v0, 1
	bnez	t4, .L_next_candidate
	ori	t5, zero, VOICE_LOCKED_VAL
	sb	t5, VOICE_LOCK(v1)
	lw	t4, VOICE_STATE(v1)
	ori	t6, zero, VOICE_IN_USE_VAL
	andi	t5, t4, 0xff
	beqz	t5, .L_claim_voice
	srl	t7, t4, 16
	bne	t5, t6, .L_reject_candidate
	srl	t6, t4, 24
	sltu	$at, t6, a0
	bnez	$at, .L_reject_candidate
	andi	t7, t7, 0xff
	bnez	t7, .L_compare_candidate
	lw	t0, VOICE_AGE(v1)
	lbu	t7, VOICE_START(v1)
.L_compare_candidate:
	beqz	t2, .L_remember_candidate
	nop
	bne	t6, t9, .L_release_previous
	slt	t4, t7, t8
	bnez	t4, .L_release_previous
	sltu	t4, t3, t0
	beqz	t4, .L_reject_candidate
	nop
.L_release_previous:
	sb	zero, VOICE_LOCK(t2)
.L_remember_candidate:
	move	t1, v0
	move	t2, v1
	move	t3, t0
	move	t8, t7
	b	.L_next_candidate
	move	t9, t6
.L_reject_candidate:
	sb	zero, VOICE_LOCK(v1)
.L_next_candidate:
	bnez	a1, .L_scan_stealable
	addiu	a1, a1, -1
	bnez	t2, .L_detach_owner
	move	v0, t1
	jr	ra
	nor	v0, zero, zero
.L_detach_owner:
	lw	t4, VOICE_HANDLE(t2)
	nor	t5, zero, zero
	beqz	t4, .L_mark_stolen
	lui	t6, VOICE_STOLEN_LOCK_HI
	sw	zero, VOICE_HANDLE(t2)
	sb	t5, 0(t4)
.L_mark_stolen:
	ori	t6, t6, VOICE_LOCKED_VAL
	sw	t6, VOICE_LOCK(t2)
	jr	ra
	sb	v0, SOUND_STATE_LAST_VOICE(a3)
	.end	allocateSoundVoice

/* void detachVoiceHandle(signed char *handle)
 * Unbinds handle (-1) while letting the voice finish playing autonomously. */
	.globl	detachVoiceHandle
	.ent	detachVoiceHandle
detachVoiceHandle:
	lb	v0, 0(a0)
	lui	v1, %hi(g_soundVoiceState + SOUND_STATE_VOICES)
	bltz	v0, .L_no_owner
	addiu	v1, v1, %lo(g_soundVoiceState + SOUND_STATE_VOICES)
	sll	$at, v0, 2
	addu	v0, $at, v0
	sll	v0, v0, 3
	addu	v0, v0, $at
	addu	v0, v0, v1
	li	t4, VOICE_LOCKED_VAL
	lbu	v1, VOICE_LOCK(v0)
	sb	t4, VOICE_LOCK(v0)
	lw	t4, VOICE_HANDLE(v0)
	nop
	bne	t4, a0, .L_detach_unlock
	nor	t4, zero, zero
	sb	t4, 0(a0)
	sw	zero, VOICE_HANDLE(v0)
.L_detach_unlock:
	jr	ra
	sb	v1, VOICE_LOCK(v0)
.L_no_owner:
	jr	ra
	nop
	.end	detachVoiceHandle

/* void stopSoundVoice(signed char *handle)
 * Requests key-off on the next updateSoundVoices pass. */
	.globl	stopSoundVoice
	.ent	stopSoundVoice
stopSoundVoice:
	lb	v0, 0(a0)
	lui	v1, %hi(g_soundVoiceState + SOUND_STATE_VOICES)
	bltz	v0, .L_no_stop_handle
	addiu	v1, v1, %lo(g_soundVoiceState + SOUND_STATE_VOICES)
	sll	$at, v0, 2
	addu	v0, $at, v0
	sll	v0, v0, 3
	addu	v0, v0, $at
	addu	v0, v0, v1
	li	t4, VOICE_LOCKED_VAL
	lbu	v1, VOICE_LOCK(v0)
	sb	t4, VOICE_LOCK(v0)
	lw	t4, VOICE_HANDLE(v0)
	ori	t5, zero, VOICE_STOP_HALFWORD
	bne	t4, a0, .L_stop_unlock
	nop
	sh	t5, VOICE_START(v0)
.L_stop_unlock:
	jr	ra
	sb	v1, VOICE_LOCK(v0)
.L_no_stop_handle:
	jr	ra
	nop
	.end	stopSoundVoice

/* void startSoundVoice(int index, const struct SoundVoiceParams *params)
 * Populates a voice claimed by allocateSoundVoice, marks all attributes dirty, and unlocks it. */
	.globl	startSoundVoice
	.ent	startSoundVoice
startSoundVoice:
	lui	a2, %hi(g_soundVoiceState)
	addiu	a2, a2, %lo(g_soundVoiceState)
	addiu	t4, a2, SOUND_STATE_VOICES
	sll	$at, a0, 2
	addu	a0, $at, a0
	sll	a0, a0, 3
	addu	a0, a0, $at
	addu	a0, a0, t4
	li	t4, VOICE_CHANGING_VAL
	sb	t4, VOICE_LOCK(a0)
	lhu	t4, PARAMS_LENGTH(a1)
	lhu	t5, SOUND_STATE_STEP(a2)
	sb	zero, VOICE_PLAYING(a0)
	multu	t4, t5
	sw	zero, VOICE_AGE(a0)
	sw	zero, VOICE_POSITION(a0)
	lw	t4, PARAMS_VOLUME(a1)
	lw	t5, PARAMS_PITCH(a1)
	lw	t1, PARAMS_SAMPLE_ADDR(a1)
	lw	t6, PARAMS_ENVELOPE(a1)
	mflo	t7
	lb	t0, PARAMS_REVERB(a1)
	sw	t4, VOICE_VOLUME(a0)
	sw	t5, VOICE_PITCH(a0)
	sw	t1, VOICE_SAMPLE_ADDR(a0)
	sw	t6, VOICE_ENVELOPE(a0)
	sw	t7, VOICE_LENGTH(a0)
	andi	t4, t0, 0x1
	sb	t4, VOICE_REVERB(a0)
	li	t4, 1
	sb	t4, SOUND_STATE_UPDATE_REVERB(a2)
	lui	t4, VOICE_START_LOCK_HI
	ori	t4, t4, VOICE_CHANGED_ALL_LO
	jr	ra
	sw	t4, VOICE_LOCK(a0)
	.end	startSoundVoice

/* void setVoicePitch(signed char *handle, unsigned short pitch) */
	.globl	setVoicePitch
	.ent	setVoicePitch
setVoicePitch:
	lb	v0, 0(a0)
	lui	v1, %hi(g_soundVoiceState + SOUND_STATE_VOICES)
	bltz	v0, .L_no_pitch_handle
	addiu	v1, v1, %lo(g_soundVoiceState + SOUND_STATE_VOICES)
	sll	$at, v0, 2
	addu	v0, $at, v0
	sll	v0, v0, 3
	addu	v0, v0, $at
	addu	v0, v0, v1
	li	t4, VOICE_LOCKED_VAL
	lbu	v1, VOICE_LOCK(v0)
	sb	t4, VOICE_LOCK(v0)
	lw	t4, VOICE_HANDLE(v0)
	nop
	bne	t4, a0, .L_pitch_unlock
	ori	t5, zero, VOICE_CHANGING_VAL
	sb	t5, VOICE_LOCK(v0)
	lbu	t5, VOICE_CHANGED(v0)
	sh	a1, VOICE_PITCH(v0)
	ori	t5, t5, VOICE_CHANGED_PITCH_BIT
	sb	t5, VOICE_CHANGED(v0)
.L_pitch_unlock:
	jr	ra
	sb	v1, VOICE_LOCK(v0)
.L_no_pitch_handle:
	jr	ra
	nop
	.end	setVoicePitch

/* void setVoicePriority(signed char *handle, unsigned char priority) */
	.globl	setVoicePriority
	.ent	setVoicePriority
setVoicePriority:
	lb	v0, 0(a0)
	lui	a3, %hi(g_soundVoiceState)
	bltz	v0, .L_no_priority_handle
	addiu	a3, a3, %lo(g_soundVoiceState)
	addiu	v1, a3, SOUND_STATE_VOICES
	sll	$at, v0, 2
	addu	v0, $at, v0
	sll	v0, v0, 3
	addu	v0, v0, $at
	addu	v0, v0, v1
	li	t4, VOICE_LOCKED_VAL
	lbu	v1, VOICE_LOCK(v0)
	sb	t4, VOICE_LOCK(v0)
	lw	t4, VOICE_HANDLE(v0)
	nop
	bne	t4, a0, .L_priority_unlock
	nop
	sb	a1, VOICE_PRIORITY(v0)
.L_priority_unlock:
	jr	ra
	sb	v1, VOICE_LOCK(v0)
.L_no_priority_handle:
	jr	ra
	nop
	.end	setVoicePriority

/* void setVoiceVolume(signed char *handle, const union SoundVolume *volume) */
	.globl	setVoiceVolume
	.ent	setVoiceVolume
setVoiceVolume:
	lb	v0, 0(a0)
	lui	v1, %hi(g_soundVoiceState + SOUND_STATE_VOICES)
	bltz	v0, .L_no_volume_handle
	addiu	v1, v1, %lo(g_soundVoiceState + SOUND_STATE_VOICES)
	sll	$at, v0, 2
	addu	v0, $at, v0
	sll	v0, v0, 3
	addu	v0, v0, $at
	addu	v0, v0, v1
	li	t4, VOICE_LOCKED_VAL
	lbu	v1, VOICE_LOCK(v0)
	sb	t4, VOICE_LOCK(v0)
	lw	t4, VOICE_HANDLE(v0)
	li	t5, VOICE_CHANGING_VAL
	bne	t4, a0, .L_volume_unlock
	lw	a1, 0(a1)
	sb	t5, VOICE_LOCK(v0)
	lbu	t5, VOICE_CHANGED(v0)
	sw	a1, VOICE_VOLUME(v0)
	ori	t5, t5, VOICE_CHANGED_VOLUME_BIT
	sb	t5, VOICE_CHANGED(v0)
.L_volume_unlock:
	jr	ra
	sb	v1, VOICE_LOCK(v0)
.L_no_volume_handle:
	jr	ra
	nop
	.end	setVoiceVolume
