/* Hand-written Emotion Engine VU0/MMI matrix, trigonometry, and reflection-UV routines.
 *
 * Empirical non-compiler invariants in PAPX_902.03 (0x0024555c..0x00245c18):
 * - Active 4x4 matrix persists across calls in $vf28..$vf31 (one column per register);
 *   pgluSinCosDegrees returns packed (sin, cos) directly in $vf1x/$vf1y.
 * - Rotations save and restore ra with 128-bit sq/lq ra, 0(sp) on a 16-byte frame.
 * - Control flow crosses routine boundaries: pgluScaleInverseY falls directly through
 *   into pgluScale, pgluMultMatrix branches into pgluMultiplyVuMatrix, and
 *   pgluTransformVector branches backward to pre-entry helper pgluLoadUnalignedVector.
 * - pgluStoreMatrix's unaligned slow path emits qmtc2 (overwriting $vf28..$vf31) instead
 *   of qmfc2, and swaps the final sdl/sdr offsets (56/63); preserved verbatim for byte match.
 * - pgluTransformReflectionTexCoords uses software-pipelined vcallms 0x90 (3-vertex prime),
 *   trapping addi strides, and loads 1.0f/0.5f into $f0/$f1 only after priming vertex 0.
 * - Mutating routines mark gPglContext.matrixChanged = 1 (offset 2); pglu.h and
 *   pgl_context.h declare the C entry points. */

#include <regdef.h>

#define PGL_CONTEXT_MATRIX_CHANGED 2
#define ALIGN16_MASK               0xf
#define MTX_COL0                   0
#define MTX_COL1                   16
#define MTX_COL2                   32
#define MTX_COL3                   48
#define VU0_PROG_MULT_MATRIX       0x0
#define VU0_PROG_REFLECT_TEXCOORD  0x90
#define FLOAT_BITS_ONE_HI          0x3f80
#define FLOAT_BITS_HALF_HI         0x3f00
#define VEC3_STRIDE                12
#define UV2_STRIDE                 8
#define PREF_LOAD_STREAM           0
#define PREF_DISTANCE              64
#define RA_SAVE_FRAME              16

	.text
	.set	noreorder
	.set	noat

/* void pgluSinCosDegrees(float angle)
 * Returns sine in $vf1x and cosine in $vf1y. Reduces angle to [-pi, pi], folds to a quarter
 * turn, and evaluates a shared degree-9 odd polynomial for both sine and cosine. */
	.globl	pgluSinCosDegrees
	.ent	pgluSinCosDegrees
pgluSinCosDegrees:
	li.s	$f0, 0.017453292
	li.s	$f1, 3.1415927
	mul.s	$f12, $f12, $f0
	li.s	$f5, 6.2831855
.L_reduce_above_pi:
	c.lt.s	$f1, $f12
	sub.s	$f12, $f12, $f5
	nop
	nop
	nop
	bc1t	.L_reduce_above_pi
	mtc1	zero, $f0
	add.s	$f12, $f12, $f5
	sub.s	$f2, $f0, $f1
.L_reduce_below_minus_pi:
	c.lt.s	$f12, $f2
	add.s	$f12, $f12, $f5
	bc1t	.L_reduce_below_minus_pi
	nop
	sub.s	$f12, $f12, $f5
	c.lt.s	$f12, $f0
	li.s	$f3, 1.5707964
	bc1t	.L_fold_negative_angle
	sub.s	$f4, $f0, $f3
	c.lt.s	$f3, $f12
	sub.s	$f13, $f3, $f12
	bc1f	.L_pack_sine_arguments
	nop
	b	.L_pack_sine_arguments
	sub.s	$f12, $f1, $f12
.L_fold_negative_angle:
	c.lt.s	$f12, $f4
	add.s	$f13, $f12, $f3
	bc1f	.L_pack_sine_arguments
	sub.s	$f1, $f0, $f1
	sub.s	$f12, $f1, $f12
.L_pack_sine_arguments:
	mfc1	t0, $f12
	mfc1	t1, $f13
	pextlw	t0, t0, t0
	pextlw	t1, t1, t1
	pextlw	t0, t1, t0
	qmtc2.i	t0, $vf1
	vmul.zw	$vf1, $vf1, $vf1
	vmulaw.xyzw	ACC, $vf1, $vf0w
	vmulz.xz	$vf2, $vf1, $vf1z
	vmulw.yw	$vf2, $vf1, $vf1w
	lui	t0, %hi(gSineCoefficients)
	lqc2	$vf6, %lo(gSineCoefficients)(t0)
	vmulz.x	$vf3, $vf2, $vf1z
	vmulw.y	$vf3, $vf2, $vf1w
	vmulz.x	$vf4, $vf2, $vf2z
	vmulw.y	$vf4, $vf2, $vf2w
	vmaddax.xyzw	ACC, $vf2, $vf6x
	vmulz.x	$vf5, $vf3, $vf2z
	vmulw.y	$vf5, $vf3, $vf2w
	vmadday.xyzw	ACC, $vf3, $vf6y
	vmaddaz.xyzw	ACC, $vf4, $vf6z
	jr	ra
	vmaddw.xyzw	$vf1, $vf5, $vf6w
	.end	pgluSinCosDegrees

/* Loads the 4x4 identity matrix into $vf28..$vf31. */
	.globl	pgluLoadIdentity
	.ent	pgluLoadIdentity
pgluLoadIdentity:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	vsub.xyzw	$vf29, $vf0, $vf0
	vsub.xyzw	$vf28, $vf0, $vf0
	vmove.xyzw	$vf31, $vf0
	vmr32.xyzw	$vf30, $vf0
	vaddw.y	$vf29, $vf0, $vf0w
	vaddw.x	$vf28, $vf0, $vf0w
	li	v1, 1
	jr	ra
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	.end	pgluLoadIdentity

/* Resets the 3x3 rotation/scale basis to identity while preserving translation in $vf31. */
	.globl	pgluResetBasis
	.ent	pgluResetBasis
pgluResetBasis:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	vsub.xyz	$vf29, $vf0, $vf0
	vsub.xyz	$vf28, $vf0, $vf0
	vmr32.xyz	$vf30, $vf0
	vaddw.y	$vf29, $vf29, $vf0w
	vaddw.x	$vf28, $vf28, $vf0w
	li	v1, 1
	jr	ra
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	.end	pgluResetBasis

/* Clears the xyz translation column in $vf31 while preserving the basis. */
	.globl	pgluResetTranslation
	.ent	pgluResetTranslation
pgluResetTranslation:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	vsub.xyz	$vf31, $vf0, $vf0
	li	v1, 1
	jr	ra
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	.end	pgluResetTranslation

/* void pgluLoadMatrix(const float *matrix)
 * Loads a 4x4 matrix from aligned or unaligned memory into $vf28..$vf31. */
	.globl	pgluLoadMatrix
	.ent	pgluLoadMatrix
pgluLoadMatrix:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	andi	t0, a0, ALIGN16_MASK
	bnez	t0, .L_load_unaligned_matrix
	vnop
	lqc2	$vf28, MTX_COL0(a0)
	lqc2	$vf29, MTX_COL1(a0)
	lqc2	$vf30, MTX_COL2(a0)
	lqc2	$vf31, MTX_COL3(a0)
	jr	ra
	nop
.L_load_unaligned_matrix:
	ldl	t0, (MTX_COL0 + 7)(a0)
	ldr	t0, (MTX_COL0 + 0)(a0)
	ldl	t1, (MTX_COL0 + 15)(a0)
	ldr	t1, (MTX_COL0 + 8)(a0)
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf28
	ldl	t0, (MTX_COL1 + 7)(a0)
	ldr	t0, (MTX_COL1 + 0)(a0)
	ldl	t1, (MTX_COL1 + 15)(a0)
	ldr	t1, (MTX_COL1 + 8)(a0)
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf29
	ldl	t0, (MTX_COL2 + 7)(a0)
	ldr	t0, (MTX_COL2 + 0)(a0)
	ldl	t1, (MTX_COL2 + 15)(a0)
	ldr	t1, (MTX_COL2 + 8)(a0)
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf30
	ldl	t0, (MTX_COL3 + 7)(a0)
	ldr	t0, (MTX_COL3 + 0)(a0)
	ldl	t1, (MTX_COL3 + 15)(a0)
	ldr	t1, (MTX_COL3 + 8)(a0)
	pcpyld	t0, t1, t0
	jr	ra
	qmtc2	t0, $vf31
	.end	pgluLoadMatrix

/* void pgluStoreMatrix(float *matrix)
 * Writes $vf28..$vf31 to memory. On an unaligned destination, the original emits qmtc2
 * instead of qmfc2 (clobbering $vf28..$vf31) and swaps the final sdl/sdr offsets (56/63). */
	.globl	pgluStoreMatrix
	.ent	pgluStoreMatrix
pgluStoreMatrix:
	andi	t0, a0, ALIGN16_MASK
	bnez	t0, .L_store_unaligned_matrix
	vnop
	sqc2	$vf28, MTX_COL0(a0)
	sqc2	$vf29, MTX_COL1(a0)
	sqc2	$vf30, MTX_COL2(a0)
	jr	ra
	sqc2	$vf31, MTX_COL3(a0)
.L_store_unaligned_matrix:
	qmtc2	t1, $vf28
	sdl	t1, (MTX_COL0 + 7)(a0)
	sdr	t1, (MTX_COL0 + 0)(a0)
	pcpyud	t1, t1, t1
	sdl	t1, (MTX_COL0 + 15)(a0)
	sdr	t1, (MTX_COL0 + 8)(a0)
	qmtc2	t1, $vf29
	sdl	t1, (MTX_COL1 + 7)(a0)
	sdr	t1, (MTX_COL1 + 0)(a0)
	pcpyud	t1, t1, t1
	sdl	t1, (MTX_COL1 + 15)(a0)
	sdr	t1, (MTX_COL1 + 8)(a0)
	qmtc2	t1, $vf30
	sdl	t1, (MTX_COL2 + 7)(a0)
	sdr	t1, (MTX_COL2 + 0)(a0)
	pcpyud	t1, t1, t1
	sdl	t1, (MTX_COL2 + 15)(a0)
	sdr	t1, (MTX_COL2 + 8)(a0)
	qmtc2	t1, $vf31
	sdl	t1, (MTX_COL3 + 7)(a0)
	sdr	t1, (MTX_COL3 + 0)(a0)
	pcpyud	t1, t1, t1
	sdl	t1, (MTX_COL3 + 8)(a0)
	jr	ra
	sdr	t1, (MTX_COL3 + 15)(a0)
	.end	pgluStoreMatrix

/* Multiplies the current matrix in $vf28..$vf31 by the factor already in $vf1..$vf4. */
	.p2align 2
	.globl	pgluMultiplyVuMatrix
	.ent	pgluMultiplyVuMatrix
pgluMultiplyVuMatrix:
.L_multiply_vu_matrix:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	vcallms	VU0_PROG_MULT_MATRIX
	jr	ra
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	.end	pgluMultiplyVuMatrix

/* void pgluMultMatrix(const float *matrix)
 * Loads a 4x4 factor into $vf1..$vf4 and branches into pgluMultiplyVuMatrix. */
	.globl	pgluMultMatrix
	.ent	pgluMultMatrix
pgluMultMatrix:
	andi	t0, a0, ALIGN16_MASK
	bnez	t0, .L_load_unaligned_factor
	vnop
	lqc2	$vf1, MTX_COL0(a0)
	lqc2	$vf2, MTX_COL1(a0)
	lqc2	$vf3, MTX_COL2(a0)
	b	.L_multiply_vu_matrix
	lqc2	$vf4, MTX_COL3(a0)
.L_load_unaligned_factor:
	ldl	t0, (MTX_COL0 + 7)(a0)
	ldr	t0, (MTX_COL0 + 0)(a0)
	ldl	t1, (MTX_COL0 + 15)(a0)
	ldr	t1, (MTX_COL0 + 8)(a0)
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf1
	ldl	t0, (MTX_COL1 + 7)(a0)
	ldr	t0, (MTX_COL1 + 0)(a0)
	ldl	t1, (MTX_COL1 + 15)(a0)
	ldr	t1, (MTX_COL1 + 8)(a0)
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf2
	ldl	t0, (MTX_COL2 + 7)(a0)
	ldr	t0, (MTX_COL2 + 0)(a0)
	ldl	t1, (MTX_COL2 + 15)(a0)
	ldr	t1, (MTX_COL2 + 8)(a0)
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf3
	ldl	t0, (MTX_COL3 + 7)(a0)
	ldr	t0, (MTX_COL3 + 0)(a0)
	ldl	t1, (MTX_COL3 + 15)(a0)
	ldr	t1, (MTX_COL3 + 8)(a0)
	pcpyld	t0, t1, t0
	b	.L_multiply_vu_matrix
	qmtc2	t0, $vf4
	.end	pgluMultMatrix

/* void pgluTranslate(float x, float y, float z) */
	.globl	pgluTranslate
	.ent	pgluTranslate
pgluTranslate:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	mfc1	a0, $f12
	mfc1	a1, $f13
	mfc1	a2, $f14
	qmtc2.i	a0, $vf1
	qmtc2	a1, $vf2
	qmtc2	a2, $vf3
	vmulax.xyzw	ACC, $vf28, $vf1x
	vmaddax.xyzw	ACC, $vf29, $vf2x
	vmaddax.xyzw	ACC, $vf30, $vf3x
	jr	ra
	vmaddw.xyzw	$vf31, $vf31, $vf0w
	.end	pgluTranslate

/* void pgluScaleInverseY(float scale)
 * Sets (x, y, z) = (1.0f, 1.0f / scale, 1.0f) and falls straight through into pgluScale. */
	.globl	pgluScaleInverseY
	.ent	pgluScaleInverseY
pgluScaleInverseY:
	nop
	lui	v0, FLOAT_BITS_ONE_HI
	mtc1	v0, $f14
	div.s	$f13, $f14, $f12
	mtc1	v0, $f12
	/* falls through to pgluScale */
	.end	pgluScaleInverseY

/* void pgluScale(float x, float y, float z) */
	.globl	pgluScale
	.ent	pgluScale
pgluScale:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	mfc1	a0, $f12
	mfc1	a1, $f13
	mfc1	a2, $f14
	vnop
	qmtc2	a0, $vf1
	qmtc2	a1, $vf2
	qmtc2	a2, $vf3
	vmulx.xyzw	$vf28, $vf28, $vf1x
	vmulx.xyzw	$vf29, $vf29, $vf2x
	jr	ra
	vmulx.xyzw	$vf30, $vf30, $vf3x
	.end	pgluScale

/* void pgluRotateX(float degrees) */
	.globl	pgluRotateX
	.ent	pgluRotateX
pgluRotateX:
	addiu	sp, sp, -RA_SAVE_FRAME
	sq	ra, 0(sp)
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	jal	pgluSinCosDegrees
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	vsubx.x	$vf2, $vf0, $vf1x
	vmulay.xyzw	ACC, $vf29, $vf1y
	vmaddx.xyzw	$vf3, $vf30, $vf1x
	vmulay.xyzw	ACC, $vf30, $vf1y
	vmaddx.xyzw	$vf30, $vf29, $vf2x
	lq	ra, 0(sp)
	addiu	sp, sp, RA_SAVE_FRAME
	jr	ra
	vmulw.xyzw	$vf29, $vf3, $vf0w
	.end	pgluRotateX

/* void pgluRotateY(float degrees) */
	.globl	pgluRotateY
	.ent	pgluRotateY
pgluRotateY:
	addiu	sp, sp, -RA_SAVE_FRAME
	sq	ra, 0(sp)
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	jal	pgluSinCosDegrees
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	vsubx.x	$vf2, $vf0, $vf1x
	vmulax.xyzw	ACC, $vf28, $vf1x
	vmaddy.xyzw	$vf3, $vf30, $vf1y
	vmulay.xyzw	ACC, $vf28, $vf1y
	vmaddx.xyzw	$vf28, $vf30, $vf2x
	lq	ra, 0(sp)
	addiu	sp, sp, RA_SAVE_FRAME
	jr	ra
	vmulw.xyzw	$vf30, $vf3, $vf0w
	.end	pgluRotateY

/* void pgluRotateZ(float degrees) */
	.globl	pgluRotateZ
	.ent	pgluRotateZ
pgluRotateZ:
	addiu	sp, sp, -RA_SAVE_FRAME
	sq	ra, 0(sp)
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	jal	pgluSinCosDegrees
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	vsubx.x	$vf2, $vf0, $vf1x
	vmulay.xyzw	ACC, $vf28, $vf1y
	vmaddx.xyzw	$vf3, $vf29, $vf1x
	vmulay.xyzw	ACC, $vf29, $vf1y
	vmaddx.xyzw	$vf29, $vf28, $vf2x
	lq	ra, 0(sp)
	addiu	sp, sp, RA_SAVE_FRAME
	jr	ra
	vmulw.xyzw	$vf28, $vf3, $vf0w
	.end	pgluRotateZ

/* Inverts a rigid transform in $vf28..$vf31: transposes the 3x3 basis with MMI shuffles
 * and multiplies it by the negated translation. */
	.globl	pgluInvertRigidMatrix
	.ent	pgluInvertRigidMatrix
pgluInvertRigidMatrix:
	lui	v0, %hi(gPglContext)
	addiu	v0, v0, %lo(gPglContext)
	li	v1, 1
	sb	v1, PGL_CONTEXT_MATRIX_CHANGED(v0)
	vsub.xyz	$vf31, $vf0, $vf31
	qmfc2	t0, $vf28
	qmfc2	t1, $vf29
	qmfc2	t2, $vf30
	pextlw	a0, t1, t0
	pextuw	a1, t1, t0
	pextlw	a2, zero, t2
	pextuw	a3, zero, t2
	pcpyld	t0, a2, a0
	pcpyud	t1, a0, a2
	pcpyld	t2, a3, a1
	qmtc2	t0, $vf28
	qmtc2	t1, $vf29
	qmtc2	t2, $vf30
	vmulax.xyz	ACC, $vf28, $vf31x
	vmadday.xyz	ACC, $vf29, $vf31y
	jr	ra
	vmaddz.xyz	$vf31, $vf30, $vf31z
	.end	pgluInvertRigidMatrix

/* Pre-entry slow path for pgluTransformVector: loads an unaligned 16-byte vector. */
	.globl	pgluLoadUnalignedVector
	.ent	pgluLoadUnalignedVector
pgluLoadUnalignedVector:
.L_load_unaligned_vector:
	ldr	t0, 0(a1)
	ldl	t0, 7(a1)
	ldr	t1, 8(a1)
	ldl	t1, 15(a1)
	pcpyld	t0, t1, t0
	b	.L_transform_vector
	qmtc2	t0, $vf1
	.end	pgluLoadUnalignedVector

/* void pgluTransformVector(void *out, const void *in)
 * Multiplies a 4-float vector by the current matrix in $vf28..$vf31. */
	.globl	pgluTransformVector
	.ent	pgluTransformVector
pgluTransformVector:
	andi	v0, a1, ALIGN16_MASK
	bnez	v0, .L_load_unaligned_vector
	vnop
	lqc2	$vf1, 0(a1)
.L_transform_vector:
	vmulax.xyzw	ACC, $vf28, $vf1x
	vmadday.xyzw	ACC, $vf29, $vf1y
	vmaddaz.xyzw	ACC, $vf30, $vf1z
	vmaddw.xyzw	$vf1, $vf31, $vf1w
	andi	v0, a0, ALIGN16_MASK
	bnel	v0, zero, .L_store_unaligned_vector
	qmfc2	t0, $vf1
	jr	ra
	sqc2	$vf1, 0(a0)
.L_store_unaligned_vector:
	sdr	t0, 0(a0)
	sdl	t0, 7(a0)
	pcpyud	t0, t0, t0
	sdr	t0, 8(a0)
	jr	ra
	sdl	t0, 15(a0)
	.end	pgluTransformVector

/* void pgluTransformReflectionTexCoords(void *out, void *vertices, void *normals,
 *                                       void *texcoords, int count)
 * Computes sphere-map (s, t) reflection coordinates for count 3-float vertices using
 * VU0 microprogram 0x90 (three vertices in flight; $vf20..$vf23 must be loaded beforehand).
 * Constants 1.0f ($f0) and 0.5f ($f1) are loaded after the first vertex is primed. */
	nop
	.globl	pgluTransformReflectionTexCoords
	.ent	pgluTransformReflectionTexCoords
pgluTransformReflectionTexCoords:
	beqz	t0, .L_transform_return
	sll	a3, t0, 3
	beqz	a1, .L_transform_return
	addu	a3, a0, a3
	beqz	a2, .L_transform_return
	ldr	v0, 0(a1)
	li	t2, 3
	ldl	v0, 7(a1)
	lw	v1, 8(a1)
	ldr	t0, 0(a2)
	ldl	t0, 7(a2)
	lw	t1, 8(a2)
.L_prime_transform_pipeline:
	pcpyld	v0, v1, v0
	qmtc2.i	v0, $vf1
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf2
	vmul.xyzw	$vf4, $vf3, $vf3
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a1)
	vcallms	VU0_PROG_REFLECT_TEXCOORD
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a2)
	addi	a1, a1, VEC3_STRIDE
	pref	PREF_LOAD_STREAM, 0(a0)
	addi	a2, a2, VEC3_STRIDE
	ldr	v0, 0(a1)
	ldl	v0, 7(a1)
	lw	v1, 8(a1)
	ldr	t0, 0(a2)
	addiu	t2, t2, -1
	ldl	t0, 7(a2)
	bnez	t2, .L_prime_transform_pipeline
	lw	t1, 8(a2)
	pcpyld	v0, v1, v0
	qmtc2.i	v0, $vf1
	vmul.xyzw	$vf4, $vf3, $vf3
	qmfc2	v0, $vf7
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf2
	vcallms	VU0_PROG_REFLECT_TEXCOORD
	mtc1	v0, $f2
	pcpyud	t0, v0, zero
	mtc1	t0, $f4
	dsrl32	v1, v0, 0
	mtc1	v1, $f3
	add.s	$f4, $f4, $f0
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a1)
	addiu	a1, a1, VEC3_STRIDE
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a2)
	mula.s	$f2, $f2
	addiu	a2, a2, VEC3_STRIDE
	madda.s	$f3, $f3
	ldr	v0, 0(a1)
	madd.s	$f4, $f4, $f4
	ldl	v0, 7(a1)
	mov.s	$f5, $f2
	lw	v1, 8(a1)
	mov.s	$f6, $f3
	ldr	t0, 0(a2)
	rsqrt.s	$f7, $f1, $f4
	ldl	t0, 7(a2)
	nop
	lw	t1, 8(a2)
	lui	t2, FLOAT_BITS_ONE_HI
	mtc1	t2, $f0
	lui	t2, FLOAT_BITS_HALF_HI
	mtc1	t2, $f1
.L_transform_pair:
	pcpyld	v0, v1, v0
	qmtc2.i	v0, $vf1
	vmul.xyzw	$vf4, $vf3, $vf3
	qmfc2	v0, $vf7
	pcpyld	t0, t1, t0
	qmtc2	t0, $vf2
	vcallms	VU0_PROG_REFLECT_TEXCOORD
	mtc1	v0, $f2
	pcpyud	t0, v0, zero
	mtc1	t0, $f4
	dsrl32	v1, v0, 0
	mtc1	v1, $f3
	add.s	$f4, $f4, $f0
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a1)
	nop
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a2)
	mula.s	$f2, $f2
	pref	PREF_LOAD_STREAM, PREF_DISTANCE(a0)
	madda.s	$f3, $f3
	addiu	a1, a1, VEC3_STRIDE
	madd.s	$f4, $f4, $f4
	addiu	a2, a2, VEC3_STRIDE
	addiu	a0, a0, UV2_STRIDE
	ldr	v0, 0(a1)
	mula.s	$f1, $f0
	ldl	v0, 7(a1)
	madd.s	$f8, $f5, $f7
	lw	v1, 8(a1)
	msub.s	$f9, $f6, $f7
	ldr	t0, 0(a2)
	rsqrt.s	$f7, $f1, $f4
	ldl	t0, 7(a2)
	mov.s	$f5, $f2
	lw	t1, 8(a2)
	mov.s	$f6, $f3
	swc1	$f8, -UV2_STRIDE(a0)
	bne	a0, a3, .L_transform_pair
	swc1	$f9, -(UV2_STRIDE / 2)(a0)
.L_transform_return:
	jr	ra
	nop
	.end	pgluTransformReflectionTexCoords

	.section .data
	.balign	8
	.globl	gSineCoefficients
gSineCoefficients:
	.float	-0.16666657, 0.0083330255, -0.00019807414, 2.601887e-06

/* Polyphony Digital's retail build compiled gPglContext (aligned(64), 0xa00 bytes)
 * with ee-gcc's Oct 25, 1999 ASM_OUTPUT_ALIGNED_COMMON (.comm sym, size, align).
 * The pinned July 990721 cc1 frontend omits the alignment argument on .comm, so this
 * tentative common declaration merges the 64-byte alignment under standard ELF
 * SHN_COMMON rules alongside pglu_textures.c's C definition. */
	.comm	gPglContext, 0xa00, 64
