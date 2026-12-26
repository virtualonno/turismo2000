/* The current matrix on VU0, sine and cosine, and texture coordinates for reflections.
 *
 * The current matrix lives in vf28 to vf31, one column in each: the three axes and the
 * translation. It stays there from one call to the next. A routine that changes it sets
 * gPglContext.matrixChanged. One that takes a matrix or a vector in memory also accepts an
 * address that isn't a multiple of 16. pglu.h and pgl_context.h declare the routines for C. */

	.text
	.set	noreorder
	.set	noat
	.set	nomacro

/* void pgluSinCosDegrees(float angle)
 * Returns the sine in vf1x and the cosine in vf1y. The angle is brought to between -pi and pi and
 * folded to a quarter turn. One polynomial of the ninth degree then gives both: the cosine is the
 * sine of what is missing to a quarter turn. */
	.globl	pgluSinCosDegrees
	.ent	pgluSinCosDegrees
pgluSinCosDegrees:
	.set	macro
	l.s	$f0, g_litRadiansPerDegree
	l.s	$f1, g_litAnglePi
	mul.s	$f12, $f12, $f0
	l.s	$f5, g_litAngleTwoPi
	.set	nomacro
.L_reduce_above_pi:
	c.lt.s	$f1, $f12
	sub.s	$f12, $f12, $f5
	nop
	nop
	nop
	bc1t	.L_reduce_above_pi
	mtc1	$0, $f0
	add.s	$f12, $f12, $f5
	sub.s	$f2, $f0, $f1
.L_reduce_below_minus_pi:
	c.lt.s	$f12, $f2
	add.s	$f12, $f12, $f5
	bc1t	.L_reduce_below_minus_pi
	nop
	sub.s	$f12, $f12, $f5
	c.lt.s	$f12, $f0
	.set	macro
	l.s	$f3, g_litAngleHalfPi
	.set	nomacro
	bc1t	.L_fold_negative_angle
	sub.s	$f4, $f0, $f3
	c.lt.s	$f3, $f12
	sub.s	$f13, $f3, $f12
	bc1f	.L_pack_sine_arguments
	nop
	beq	$0, $0, .L_pack_sine_arguments
	sub.s	$f12, $f1, $f12
.L_fold_negative_angle:
	c.lt.s	$f12, $f4
	add.s	$f13, $f12, $f3
	bc1f	.L_pack_sine_arguments
	sub.s	$f1, $f0, $f1
	sub.s	$f12, $f1, $f12
.L_pack_sine_arguments:
	mfc1	$8, $f12
	mfc1	$9, $f13
	pextlw	$8, $8, $8
	pextlw	$9, $9, $9
	pextlw	$8, $9, $8
	qmtc2.i	$8, $vf1
	vmul.zw	$vf1, $vf1, $vf1
	vmulaw.xyzw	ACC, $vf1, $vf0w
	vmulz.xz	$vf2, $vf1, $vf1z
	vmulw.yw	$vf2, $vf1, $vf1w
	lui	$8, %hi(gSineCoefficients)
	lqc2	$vf6, %lo(gSineCoefficients)($8)
	vmulz.x	$vf3, $vf2, $vf1z
	vmulw.y	$vf3, $vf2, $vf1w
	vmulz.x	$vf4, $vf2, $vf2z
	vmulw.y	$vf4, $vf2, $vf2w
	vmaddax.xyzw	ACC, $vf2, $vf6x
	vmulz.x	$vf5, $vf3, $vf2z
	vmulw.y	$vf5, $vf3, $vf2w
	vmadday.xyzw	ACC, $vf3, $vf6y
	vmaddaz.xyzw	ACC, $vf4, $vf6z
	jr	$31
	vmaddw.xyzw	$vf1, $vf5, $vf6w
	.end	pgluSinCosDegrees

/* The identity matrix. */
	.globl	pgluLoadIdentity
	.ent	pgluLoadIdentity
pgluLoadIdentity:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	vsub.xyzw	$vf29, $vf0, $vf0
	vsub.xyzw	$vf28, $vf0, $vf0
	vmove.xyzw	$vf31, $vf0
	vmr32.xyzw	$vf30, $vf0
	vaddw.y	$vf29, $vf0, $vf0w
	vaddw.x	$vf28, $vf0, $vf0w
	addiu	$3, $0, 1
	jr	$31
	sb	$3, 2($2)
	.end	pgluLoadIdentity

/* The axes of the identity matrix. The translation stays. */
	.globl	pgluResetBasis
	.ent	pgluResetBasis
pgluResetBasis:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	vsub.xyz	$vf29, $vf0, $vf0
	vsub.xyz	$vf28, $vf0, $vf0
	vmr32.xyz	$vf30, $vf0
	vaddw.y	$vf29, $vf29, $vf0w
	vaddw.x	$vf28, $vf28, $vf0w
	addiu	$3, $0, 1
	jr	$31
	sb	$3, 2($2)
	.end	pgluResetBasis

/* No translation. The axes stay. */
	.globl	pgluResetTranslation
	.ent	pgluResetTranslation
pgluResetTranslation:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	vsub.xyz	$vf31, $vf0, $vf0
	addiu	$3, $0, 1
	jr	$31
	sb	$3, 2($2)
	.end	pgluResetTranslation

/* The matrix in memory becomes the current one. */
	.globl	pgluLoadMatrix
	.ent	pgluLoadMatrix
pgluLoadMatrix:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	sb	$3, 2($2)
	andi	$8, $4, 0xf
	bne	$8, $0, .L_load_unaligned_matrix
	vnop
	lqc2	$vf28, 0($4)
	lqc2	$vf29, 16($4)
	lqc2	$vf30, 32($4)
	lqc2	$vf31, 48($4)
	jr	$31
	nop
.L_load_unaligned_matrix:
	ldl	$8, 7($4)
	ldr	$8, 0($4)
	ldl	$9, 15($4)
	ldr	$9, 8($4)
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf28
	ldl	$8, 23($4)
	ldr	$8, 16($4)
	ldl	$9, 31($4)
	ldr	$9, 24($4)
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf29
	ldl	$8, 39($4)
	ldr	$8, 32($4)
	ldl	$9, 47($4)
	ldr	$9, 40($4)
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf30
	ldl	$8, 55($4)
	ldr	$8, 48($4)
	ldl	$9, 63($4)
	ldr	$9, 56($4)
	pcpyld	$8, $9, $8
	jr	$31
	qmtc2	$8, $vf31
	.end	pgluLoadMatrix

/* Writes the current matrix to memory. For an address that isn't a multiple of 16 the original has
 * qmtc2 where it needs qmfc2: it overwrites the current matrix and stores nothing useful. */
	.globl	pgluStoreMatrix
	.ent	pgluStoreMatrix
pgluStoreMatrix:
	andi	$8, $4, 0xf
	bne	$8, $0, .L_store_unaligned_matrix
	vnop
	sqc2	$vf28, 0($4)
	sqc2	$vf29, 16($4)
	sqc2	$vf30, 32($4)
	jr	$31
	sqc2	$vf31, 48($4)
.L_store_unaligned_matrix:
	qmtc2	$9, $vf28
	sdl	$9, 7($4)
	sdr	$9, 0($4)
	pcpyud	$9, $9, $9
	sdl	$9, 15($4)
	sdr	$9, 8($4)
	qmtc2	$9, $vf29
	sdl	$9, 23($4)
	sdr	$9, 16($4)
	pcpyud	$9, $9, $9
	sdl	$9, 31($4)
	sdr	$9, 24($4)
	qmtc2	$9, $vf30
	sdl	$9, 39($4)
	sdr	$9, 32($4)
	pcpyud	$9, $9, $9
	sdl	$9, 47($4)
	sdr	$9, 40($4)
	qmtc2	$9, $vf31
	sdl	$9, 55($4)
	sdr	$9, 48($4)
	pcpyud	$9, $9, $9
	sdl	$9, 56($4)
	jr	$31
	sdr	$9, 63($4)
	.end	pgluStoreMatrix

/* Multiplies the current matrix by the one in vf1 to vf4. */
	.p2align 2
	.globl	pgluMultiplyVuMatrix
	.ent	pgluMultiplyVuMatrix
pgluMultiplyVuMatrix:
.L_multiply_vu_matrix:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	vcallms	0x0
	jr	$31
	sb	$3, 2($2)
	.end	pgluMultiplyVuMatrix

/* Multiplies the current matrix by one in memory. Continues in pgluMultiplyVuMatrix. */
	.globl	pgluMultMatrix
	.ent	pgluMultMatrix
pgluMultMatrix:
	andi	$8, $4, 0xf
	bne	$8, $0, .L_load_unaligned_factor
	vnop
	lqc2	$vf1, 0($4)
	lqc2	$vf2, 16($4)
	lqc2	$vf3, 32($4)
	beq	$0, $0, .L_multiply_vu_matrix
	lqc2	$vf4, 48($4)
.L_load_unaligned_factor:
	ldl	$8, 7($4)
	ldr	$8, 0($4)
	ldl	$9, 15($4)
	ldr	$9, 8($4)
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf1
	ldl	$8, 23($4)
	ldr	$8, 16($4)
	ldl	$9, 31($4)
	ldr	$9, 24($4)
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf2
	ldl	$8, 39($4)
	ldr	$8, 32($4)
	ldl	$9, 47($4)
	ldr	$9, 40($4)
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf3
	ldl	$8, 55($4)
	ldr	$8, 48($4)
	ldl	$9, 63($4)
	ldr	$9, 56($4)
	pcpyld	$8, $9, $8
	beq	$0, $0, .L_multiply_vu_matrix
	qmtc2	$8, $vf4
	.end	pgluMultMatrix

/* void pgluTranslate(float x, float y, float z) */
	.globl	pgluTranslate
	.ent	pgluTranslate
pgluTranslate:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	sb	$3, 2($2)
	mfc1	$4, $f12
	mfc1	$5, $f13
	mfc1	$6, $f14
	qmtc2.i	$4, $vf1
	qmtc2	$5, $vf2
	qmtc2	$6, $vf3
	vmulax.xyzw	ACC, $vf28, $vf1x
	vmaddax.xyzw	ACC, $vf29, $vf2x
	vmaddax.xyzw	ACC, $vf30, $vf3x
	jr	$31
	vmaddw.xyzw	$vf31, $vf31, $vf0w
	.end	pgluTranslate

/* void pgluScaleInverseY(float scale)
 * Divides the y axis by scale. Continues in pgluScale. */
	.globl	pgluScaleInverseY
	.ent	pgluScaleInverseY
pgluScaleInverseY:
	nop
	lui	$2, 0x3f80
	mtc1	$2, $f14
	div.s	$f13, $f14, $f12
	mtc1	$2, $f12
	/* falls through to pgluScale */
	.end	pgluScaleInverseY

/* void pgluScale(float x, float y, float z) */
	.globl	pgluScale
	.ent	pgluScale
pgluScale:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	sb	$3, 2($2)
	mfc1	$4, $f12
	mfc1	$5, $f13
	mfc1	$6, $f14
	vnop
	qmtc2	$4, $vf1
	qmtc2	$5, $vf2
	qmtc2	$6, $vf3
	vmulx.xyzw	$vf28, $vf28, $vf1x
	vmulx.xyzw	$vf29, $vf29, $vf2x
	jr	$31
	vmulx.xyzw	$vf30, $vf30, $vf3x
	.end	pgluScale

/* The angles are in degrees. */
	.globl	pgluRotateX
	.ent	pgluRotateX
pgluRotateX:
	addiu	$29, $29, -16
	sq	$31, 0($29)
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	jal	pgluSinCosDegrees
	sb	$3, 2($2)
	vsubx.x	$vf2, $vf0, $vf1x
	vmulay.xyzw	ACC, $vf29, $vf1y
	vmaddx.xyzw	$vf3, $vf30, $vf1x
	vmulay.xyzw	ACC, $vf30, $vf1y
	vmaddx.xyzw	$vf30, $vf29, $vf2x
	lq	$31, 0($29)
	addiu	$29, $29, 16
	jr	$31
	vmulw.xyzw	$vf29, $vf3, $vf0w
	.end	pgluRotateX

	.globl	pgluRotateY
	.ent	pgluRotateY
pgluRotateY:
	addiu	$29, $29, -16
	sq	$31, 0($29)
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	jal	pgluSinCosDegrees
	sb	$3, 2($2)
	vsubx.x	$vf2, $vf0, $vf1x
	vmulax.xyzw	ACC, $vf28, $vf1x
	vmaddy.xyzw	$vf3, $vf30, $vf1y
	vmulay.xyzw	ACC, $vf28, $vf1y
	vmaddx.xyzw	$vf28, $vf30, $vf2x
	lq	$31, 0($29)
	addiu	$29, $29, 16
	jr	$31
	vmulw.xyzw	$vf30, $vf3, $vf0w
	.end	pgluRotateY

	.globl	pgluRotateZ
	.ent	pgluRotateZ
pgluRotateZ:
	addiu	$29, $29, -16
	sq	$31, 0($29)
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	jal	pgluSinCosDegrees
	sb	$3, 2($2)
	vsubx.x	$vf2, $vf0, $vf1x
	vmulay.xyzw	ACC, $vf28, $vf1y
	vmaddx.xyzw	$vf3, $vf29, $vf1x
	vmulay.xyzw	ACC, $vf29, $vf1y
	vmaddx.xyzw	$vf29, $vf28, $vf2x
	lq	$31, 0($29)
	addiu	$29, $29, 16
	jr	$31
	vmulw.xyzw	$vf28, $vf3, $vf0w
	.end	pgluRotateZ

/* Inverts a matrix that only turns and moves: transposes the axes, and negates the translation
 * and turns it by them. */
	.globl	pgluInvertRigidMatrix
	.ent	pgluInvertRigidMatrix
pgluInvertRigidMatrix:
	lui	$2, %hi(gPglContext)
	addiu	$2, $2, %lo(gPglContext)
	addiu	$3, $0, 1
	sb	$3, 2($2)
	vsub.xyz	$vf31, $vf0, $vf31
	qmfc2	$8, $vf28
	qmfc2	$9, $vf29
	qmfc2	$10, $vf30
	pextlw	$4, $9, $8
	pextuw	$5, $9, $8
	pextlw	$6, $0, $10
	pextuw	$7, $0, $10
	pcpyld	$8, $6, $4
	pcpyud	$9, $4, $6
	pcpyld	$10, $7, $5
	qmtc2	$8, $vf28
	qmtc2	$9, $vf29
	qmtc2	$10, $vf30
	vmulax.xyz	ACC, $vf28, $vf31x
	vmadday.xyz	ACC, $vf29, $vf31y
	jr	$31
	vmaddz.xyz	$vf31, $vf30, $vf31z
	.end	pgluInvertRigidMatrix

/* A part of pgluTransformVector: loads a vector whose address isn't a multiple of 16. */
	.globl	pgluLoadUnalignedVector
	.ent	pgluLoadUnalignedVector
pgluLoadUnalignedVector:
.L_load_unaligned_vector:
	ldr	$8, 0($5)
	ldl	$8, 7($5)
	ldr	$9, 8($5)
	ldl	$9, 15($5)
	pcpyld	$8, $9, $8
	beq	$0, $0, .L_transform_vector
	qmtc2	$8, $vf1
	.end	pgluLoadUnalignedVector

/* void pgluTransformVector(void *out, const void *in)
 * Transforms a vector of four floats by the current matrix. */
	.globl	pgluTransformVector
	.ent	pgluTransformVector
pgluTransformVector:
	andi	$2, $5, 0xf
	bne	$2, $0, .L_load_unaligned_vector
	vnop
	lqc2	$vf1, 0($5)
.L_transform_vector:
	vmulax.xyzw	ACC, $vf28, $vf1x
	vmadday.xyzw	ACC, $vf29, $vf1y
	vmaddaz.xyzw	ACC, $vf30, $vf1z
	vmaddw.xyzw	$vf1, $vf31, $vf1w
	andi	$2, $4, 0xf
	bnel	$2, $0, .L_store_unaligned_vector
	qmfc2	$8, $vf1
	jr	$31
	sqc2	$vf1, 0($4)
.L_store_unaligned_vector:
	sdr	$8, 0($4)
	sdl	$8, 7($4)
	pcpyud	$8, $8, $8
	sdr	$8, 8($4)
	jr	$31
	sdl	$8, 15($4)
	.end	pgluTransformVector

/* void pgluTransformReflectionTexCoords(void *out, void *vertices, void *normals, void *texcoords,
 *                                       int count)
 * Writes the texture coordinates of a reflection, s and t, for count vertices of three floats. A
 * call of pgluReflectionTexCoords or pgluEnvironmentTexCoords with a count of 0 has to set up
 * vf20 to vf23 first. texcoords isn't used.
 *
 * VU0 gives the reflected direction x, y, z, and works on three vertices at a time. With k as
 * 0.5 / sqrt(x * x + y * y + (z + 1) * (z + 1)), s is 0.5 + x * k and t is 0.5 - y * k. The
 * constants 1.0 and 0.5 are loaded too late for the first vertex, which takes what the caller
 * has left in f0 and f1. */
	nop
	.globl	pgluTransformReflectionTexCoords
	.ent	pgluTransformReflectionTexCoords
pgluTransformReflectionTexCoords:
	beq	$8, $0, .L_transform_return
	sll	$7, $8, 3
	beq	$5, $0, .L_transform_return
	addu	$7, $4, $7
	beq	$6, $0, .L_transform_return
	ldr	$2, 0($5)
	addiu	$10, $0, 3
	ldl	$2, 7($5)
	lw	$3, 8($5)
	ldr	$8, 0($6)
	ldl	$8, 7($6)
	lw	$9, 8($6)
.L_prime_transform_pipeline:
	pcpyld	$2, $3, $2
	qmtc2.i	$2, $vf1
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf2
	vmul.xyzw	$vf4, $vf3, $vf3
	pref	0, 64($5)
	vcallms	0x90
	pref	0, 64($6)
	addi	$5, $5, 12
	pref	0, 0($4)
	addi	$6, $6, 12
	ldr	$2, 0($5)
	ldl	$2, 7($5)
	lw	$3, 8($5)
	ldr	$8, 0($6)
	addiu	$10, $10, -1
	ldl	$8, 7($6)
	bne	$10, $0, .L_prime_transform_pipeline
	lw	$9, 8($6)
	pcpyld	$2, $3, $2
	qmtc2.i	$2, $vf1
	vmul.xyzw	$vf4, $vf3, $vf3
	qmfc2	$2, $vf7
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf2
	vcallms	0x90
	mtc1	$2, $f2
	pcpyud	$8, $2, $0
	mtc1	$8, $f4
	dsrl32	$3, $2, 0
	mtc1	$3, $f3
	add.s	$f4, $f4, $f0
	pref	0, 64($5)
	addiu	$5, $5, 12
	pref	0, 64($6)
	mula.s	$f2, $f2
	addiu	$6, $6, 12
	madda.s	$f3, $f3
	ldr	$2, 0($5)
	madd.s	$f4, $f4, $f4
	ldl	$2, 7($5)
	mov.s	$f5, $f2
	lw	$3, 8($5)
	mov.s	$f6, $f3
	ldr	$8, 0($6)
	rsqrt.s	$f7, $f1, $f4
	ldl	$8, 7($6)
	nop
	lw	$9, 8($6)
	lui	$10, 0x3f80
	mtc1	$10, $f0
	lui	$10, 0x3f00
	mtc1	$10, $f1
.L_transform_pair:
	pcpyld	$2, $3, $2
	qmtc2.i	$2, $vf1
	vmul.xyzw	$vf4, $vf3, $vf3
	qmfc2	$2, $vf7
	pcpyld	$8, $9, $8
	qmtc2	$8, $vf2
	vcallms	0x90
	mtc1	$2, $f2
	pcpyud	$8, $2, $0
	mtc1	$8, $f4
	dsrl32	$3, $2, 0
	mtc1	$3, $f3
	add.s	$f4, $f4, $f0
	pref	0, 64($5)
	nop
	pref	0, 64($6)
	mula.s	$f2, $f2
	pref	0, 64($4)
	madda.s	$f3, $f3
	addiu	$5, $5, 12
	madd.s	$f4, $f4, $f4
	addiu	$6, $6, 12
	addiu	$4, $4, 8
	ldr	$2, 0($5)
	mula.s	$f1, $f0
	ldl	$2, 7($5)
	madd.s	$f8, $f5, $f7
	lw	$3, 8($5)
	msub.s	$f9, $f6, $f7
	ldr	$8, 0($6)
	rsqrt.s	$f7, $f1, $f4
	ldl	$8, 7($6)
	mov.s	$f5, $f2
	lw	$9, 8($6)
	mov.s	$f6, $f3
	swc1	$f8, -8($4)
	bne	$4, $7, .L_transform_pair
	swc1	$f9, -4($4)
.L_transform_return:
	jr	$31
	nop
	.end	pgluTransformReflectionTexCoords

	.extern	g_litRadiansPerDegree, 4
	.extern	g_litAnglePi, 4
	.extern	g_litAngleTwoPi, 4
	.extern	g_litAngleHalfPi, 4
