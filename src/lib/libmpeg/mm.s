/* The motion compensation of libmpeg.

   A predictor turns bytes of a reference picture into halfwords. $a0 points to its MpegMotion
   record, whose fields are, from offset 0: dst, shift, first, second, stride, left, right
   (include/mpeg_decode.h). Of the four macroblocks that the samples can come from, left points
   to the first row in the upper left one and right to the same row in the one beside it; the
   lower one follows each of them. The digits of a name stand for the case:

     _rix_abc    luma: rows of 16 samples
     _ri0_abc    chroma: rows of 8 samples, for Cb and then for Cr
     a = 1       averages the result with what is already there
     b = 1       half a sample to the right: averages two neighbours
     c = 1       half a sample down: averages two rows

   mtsab and qfsrv take 16 bytes that start at any byte out of two registers. */

	.text
	.set	noreorder
	.set	noat
	.set	nomacro

	.align	3
	.globl	_rix_000
	.ent	_rix_000
_rix_000:
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	sll $11, $12, 0x1
	addiu $15, $0, -1
	mtsab $13, 0x0
.L_rix_000_row:
	lq $8, 0($5)
	lq $9, 0($6)
	qfsrv $10, $9, $8
	pextlb $8, $0, $10
	pextub $9, $0, $10
	sq $8, 0($14)
	sq $9, 16($14)
	addi $7, $7, -1
	addu $5, $5, $12
	addu $14, $14, $11
	bgtz $7, .L_rix_000_row
	addu $6, $6, $12
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $10, $15, $7
	bne $10, $0, .L_rix_000_row
	daddu $15, $0, $0
	jr $31
	nop
	.end	_rix_000

	.align	3
	.globl	_ri0_000
	.ent	_ri0_000
_ri0_000:
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	sll $11, $12, 0x1
	mtsab $13, 0x0
	addiu $24, $0, -1
.L_ri0_000_plane:
	lw $7, 8($4)
	addiu $15, $0, -1
.L_ri0_000_row:
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	qfsrv $9, $8, $8
	pextlb $8, $0, $9
	sq $8, 0($14)
	addi $7, $7, -1
	addu $5, $5, $12
	addu $14, $14, $11
	bgtz $7, .L_ri0_000_row
	addu $6, $6, $12
	addiu $5, $5, 320
	addiu $6, $6, 320
	lw $7, 12($4)
	and $10, $15, $7
	bne $10, $0, .L_ri0_000_row
	daddu $15, $0, $0
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	bne $24, $0, .L_ri0_000_plane
	daddu $24, $0, $0
	jr $31
	nop
	.end	_ri0_000

	.align	3
	.globl	_rix_001
	.ent	_rix_001
_rix_001:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $24, 16($4)
	lq $8, 0($5)
	sll $12, $24, 0x1
	lq $9, 0($6)
	mtsab $13, 0x0
	qfsrv $10, $9, $8
	pextlb $8, $0, $10
	addiu $11, $0, -1
	beq $7, $0, .L_rix_001_row_tail
	pextub $9, $0, $10
.L_rix_001_row:
	addu $5, $5, $24
	addu $6, $6, $24
	lq $10, 0($5)
	lq $15, 0($6)
	qfsrv $2, $15, $10
	pextlb $10, $0, $2
	addi $7, $7, -1
	pextub $15, $0, $2
	paddh $2, $8, $10
	paddh $3, $9, $15
	por $8, $10, $0
	por $9, $15, $0
	paddh $2, $2, $25
	paddh $3, $3, $25
	psrlh $2, $2, 0x1
	psrlh $3, $3, 0x1
	sq $2, 0($14)
	sq $3, 16($14)
	bgtz $7, .L_rix_001_row
	addu $14, $14, $12
.L_rix_001_row_tail:
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_rix_001_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_001

	.align	3
	.globl	_ri0_001
	.ent	_ri0_001
_ri0_001:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	addiu $11, $0, 1
	sll $24, $12, 0x1
	mtsab $13, 0x0
.L_ri0_001_plane:
	lw $7, 8($4)
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	qfsrv $8, $8, $8
	ori $11, $11, 0x8000
	beq $7, $0, .L_ri0_001_row_tail
	pextlb $15, $0, $8
.L_ri0_001_row:
	addu $5, $5, $12
	addu $6, $6, $12
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	qfsrv $8, $8, $8
	pextlb $10, $0, $8
	addi $7, $7, -1
	paddh $9, $10, $15
	por $15, $10, $0
	paddh $10, $9, $25
	psrlh $10, $10, 0x1
	sq $10, 0($14)
	bgtz $7, .L_ri0_001_row
	addu $14, $14, $24
.L_ri0_001_row_tail:
	psrah $10, $11, 0xf
	addiu $5, $5, 320
	lw $7, 12($4)
	addiu $6, $6, 320
	and $10, $10, $7
	bne $10, $0, .L_ri0_001_row
	andi $11, $11, 0x7fff
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	andi $10, $11, 0x1
	bne $10, $0, .L_ri0_001_plane
	andi $11, $11, 0xfffe
	jr $31
	nop
	.end	_ri0_001

	.align	3
	.globl	_rix_010
	.ent	_rix_010
_rix_010:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	addiu $24, $0, 1
	lw $9, 16($4)
	sll $8, $9, 0x1
	addiu $11, $0, -1
.L_rix_010_row:
	lq $10, 0($5)
	lq $15, 0($6)
	mtsab $13, 0x0
	qfsrv $2, $15, $10
	qfsrv $3, $10, $15
	pextlb $10, $0, $2
	addi $7, $7, -1
	pextub $15, $0, $2
	mtsab $24, 0x0
	qfsrv $3, $3, $2
	pextlb $2, $0, $3
	pextub $3, $0, $3
	paddh $10, $10, $2
	paddh $15, $15, $3
	paddh $2, $10, $25
	paddh $3, $15, $25
	psrlh $2, $2, 0x1
	psrlh $3, $3, 0x1
	sq $2, 0($14)
	sq $3, 16($14)
	addu $5, $5, $9
	addu $6, $6, $9
	bgtz $7, .L_rix_010_row
	addu $14, $14, $8
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $12, $11, $7
	bne $12, $0, .L_rix_010_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_010

	.align	3
	.globl	_ri0_010
	.ent	_ri0_010
_ri0_010:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	addiu $24, $0, 1
	addiu $12, $0, -1
	lw $3, 16($4)
	sll $2, $3, 0x1
.L_ri0_010_plane:
	lw $7, 8($4)
	addiu $11, $0, -1
.L_ri0_010_row:
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	mtsab $13, 0x0
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addi $7, $7, -1
	addu $5, $5, $3
	addu $6, $6, $3
	mtsab $24, 0x0
	qfsrv $10, $0, $8
	pextlb $8, $0, $10
	paddh $10, $9, $8
	paddh $10, $10, $25
	psrlh $10, $10, 0x1
	sq $10, 0($14)
	bgtz $7, .L_ri0_010_row
	addu $14, $14, $2
	addiu $5, $5, 320
	addiu $6, $6, 320
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_ri0_010_row
	daddu $11, $0, $0
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	bne $12, $0, .L_ri0_010_plane
	daddu $12, $0, $0
	jr $31
	nop
	.end	_ri0_010

	.align	3
	.globl	_rix_011
	.ent	_rix_011
_rix_011:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	psllh $25, $25, 0x1
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	addiu $24, $0, 1
	lq $8, 0($5)
	lq $9, 0($6)
	mtsab $13, 0x0
	qfsrv $10, $9, $8
	qfsrv $15, $8, $9
	pextlb $8, $0, $10
	pextub $9, $0, $10
	addiu $11, $0, -1
	mtsab $24, 0x0
	qfsrv $15, $15, $10
	pextlb $10, $0, $15
	pextub $15, $0, $15
	paddh $8, $8, $10
	beq $7, $0, .L_rix_011_row_tail
	paddh $9, $9, $15
.L_rix_011_row:
	addu $5, $5, $12
	addu $6, $6, $12
	lq $10, 0($5)
	lq $15, 0($6)
	mtsab $13, 0x0
	qfsrv $2, $15, $10
	qfsrv $3, $10, $15
	pextlb $10, $0, $2
	addi $7, $7, -1
	pextub $15, $0, $2
	mtsab $24, 0x0
	qfsrv $3, $3, $2
	pextlb $2, $0, $3
	pextub $3, $0, $3
	paddh $10, $10, $2
	paddh $15, $15, $3
	paddh $2, $8, $10
	paddh $3, $9, $15
	por $8, $10, $0
	por $9, $15, $0
	paddh $2, $2, $25
	paddh $3, $3, $25
	psrlh $2, $2, 0x2
	psrlh $3, $3, 0x2
	sq $2, 0($14)
	sll $10, $12, 0x1
	sq $3, 16($14)
	bgtz $7, .L_rix_011_row
	addu $14, $14, $10
.L_rix_011_row_tail:
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_rix_011_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_011

	.align	3
	.globl	_ri0_011
	.ent	_ri0_011
_ri0_011:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	psllh $25, $25, 0x1
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	addiu $24, $0, 1
	addiu $11, $0, 1
.L_ri0_011_plane:
	lw $7, 8($4)
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	mtsab $13, 0x0
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addu $5, $5, $12
	ori $11, $11, 0x8000
	mtsab $24, 0x0
	qfsrv $10, $0, $8
	pextlb $8, $0, $10
	beq $7, $0, .L_ri0_011_row_tail
	paddh $15, $9, $8
.L_ri0_011_row:
	addu $6, $6, $12
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	mtsab $13, 0x0
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addi $7, $7, -1
	addu $5, $5, $12
	mtsab $24, 0x0
	qfsrv $10, $0, $8
	pextlb $8, $0, $10
	paddh $10, $9, $8
	paddh $9, $10, $15
	por $15, $10, $0
	paddh $10, $9, $25
	sll $8, $12, 0x1
	psrlh $10, $10, 0x2
	sq $10, 0($14)
	bgtz $7, .L_ri0_011_row
	addu $14, $14, $8
.L_ri0_011_row_tail:
	psrah $10, $11, 0xf
	addiu $5, $5, 320
	lw $7, 12($4)
	addiu $6, $6, 320
	and $10, $10, $7
	bne $10, $0, .L_ri0_011_row
	andi $11, $11, 0x7fff
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	andi $10, $11, 0x1
	bne $10, $0, .L_ri0_011_plane
	andi $11, $11, 0xfffe
	jr $31
	nop
	.end	_ri0_011

	.align	3
	.globl	_rix_100
	.ent	_rix_100
_rix_100:
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $9, 16($4)
	sll $8, $9, 0x1
	addiu $11, $0, -1
	mtsab $13, 0x0
.L_rix_100_row:
	lq $10, 0($5)
	lq $15, 0($6)
	qfsrv $2, $15, $10
	pextlb $10, $0, $2
	pextub $15, $0, $2
	lq $2, 0($14)
	lq $3, 16($14)
	paddh $2, $2, $10
	paddh $3, $3, $15
	pcgth $10, $2, $0
	psrlh $10, $10, 0xf
	paddh $10, $2, $10
	psrlh $2, $10, 0x1
	pcgth $10, $3, $0
	psrlh $10, $10, 0xf
	paddh $10, $3, $10
	psrlh $3, $10, 0x1
	sq $2, 0($14)
	sq $3, 16($14)
	addi $7, $7, -1
	addu $5, $5, $9
	addu $14, $14, $8
	bgtz $7, .L_rix_100_row
	addu $6, $6, $9
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $12, $11, $7
	bne $12, $0, .L_rix_100_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_100

	.align	3
	.globl	_ri0_100
	.ent	_ri0_100
_ri0_100:
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	addiu $12, $0, -1
	lw $3, 16($4)
	sll $2, $3, 0x1
	mtsab $13, 0x0
.L_ri0_100_plane:
	lw $7, 8($4)
	addiu $11, $0, -1
.L_ri0_100_row:
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addi $7, $7, -1
	addu $5, $5, $3
	addu $6, $6, $3
	lq $8, 0($14)
	paddh $10, $9, $8
	pcgth $9, $10, $0
	psrlh $9, $9, 0xf
	paddh $10, $10, $9
	psrlh $10, $10, 0x1
	sq $10, 0($14)
	bgtz $7, .L_ri0_100_row
	addu $14, $14, $2
	addiu $5, $5, 320
	addiu $6, $6, 320
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_ri0_100_row
	daddu $11, $0, $0
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	bne $12, $0, .L_ri0_100_plane
	daddu $12, $0, $0
	jr $31
	nop
	.end	_ri0_100

	.align	3
	.globl	_rix_101
	.ent	_rix_101
_rix_101:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	lq $8, 0($5)
	lq $9, 0($6)
	mtsab $13, 0x0
	qfsrv $10, $9, $8
	sll $24, $12, 0x1
	pextlb $8, $0, $10
	addiu $11, $0, -1
	beq $7, $0, .L_rix_101_row_tail
	pextub $9, $0, $10
.L_rix_101_row:
	addu $5, $5, $12
	addu $6, $6, $12
	lq $10, 0($5)
	lq $15, 0($6)
	qfsrv $2, $15, $10
	pextlb $10, $0, $2
	addi $7, $7, -1
	pextub $15, $0, $2
	paddh $2, $8, $10
	paddh $3, $9, $15
	por $8, $10, $0
	por $9, $15, $0
	paddh $2, $2, $25
	paddh $3, $3, $25
	psrlh $2, $2, 0x1
	psrlh $3, $3, 0x1
	lq $10, 0($14)
	lq $15, 16($14)
	paddh $2, $2, $10
	paddh $3, $3, $15
	pcgth $10, $2, $0
	psrlh $10, $10, 0xf
	paddh $10, $2, $10
	psrlh $2, $10, 0x1
	pcgth $10, $3, $0
	psrlh $10, $10, 0xf
	paddh $10, $3, $10
	psrlh $3, $10, 0x1
	sq $2, 0($14)
	sq $3, 16($14)
	bgtz $7, .L_rix_101_row
	addu $14, $14, $24
.L_rix_101_row_tail:
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_rix_101_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_101

	.align	3
	.globl	_ri0_101
	.ent	_ri0_101
_ri0_101:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	addiu $11, $0, 1
	sll $24, $12, 0x1
	mtsab $13, 0x0
.L_ri0_101_plane:
	lw $7, 8($4)
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	qfsrv $8, $8, $8
	ori $11, $11, 0x8000
	beq $7, $0, .L_ri0_101_row_tail
	pextlb $15, $0, $8
.L_ri0_101_row:
	addu $5, $5, $12
	addu $6, $6, $12
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	qfsrv $8, $8, $8
	pextlb $10, $0, $8
	addi $7, $7, -1
	paddh $9, $10, $15
	por $15, $10, $0
	paddh $10, $9, $25
	psrlh $10, $10, 0x1
	lq $8, 0($14)
	paddh $10, $10, $8
	pcgth $9, $10, $0
	psrlh $9, $9, 0xf
	paddh $10, $10, $9
	psrlh $10, $10, 0x1
	sq $10, 0($14)
	bgtz $7, .L_ri0_101_row
	addu $14, $14, $24
.L_ri0_101_row_tail:
	psrah $10, $11, 0xf
	addiu $5, $5, 320
	lw $7, 12($4)
	addiu $6, $6, 320
	and $10, $10, $7
	bne $10, $0, .L_ri0_101_row
	andi $11, $11, 0x7fff
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	andi $10, $11, 0x1
	bne $10, $0, .L_ri0_101_plane
	andi $11, $11, 0xfffe
	jr $31
	nop
	.end	_ri0_101

	.align	3
	.globl	_rix_110
	.ent	_rix_110
_rix_110:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	addiu $24, $0, 1
	lw $9, 16($4)
	sll $8, $9, 0x1
	addiu $11, $0, -1
.L_rix_110_row:
	lq $10, 0($5)
	lq $15, 0($6)
	mtsab $13, 0x0
	qfsrv $2, $15, $10
	qfsrv $3, $10, $15
	pextlb $10, $0, $2
	addi $7, $7, -1
	pextub $15, $0, $2
	mtsab $24, 0x0
	qfsrv $3, $3, $2
	pextlb $2, $0, $3
	pextub $3, $0, $3
	paddh $10, $10, $2
	paddh $15, $15, $3
	paddh $2, $10, $25
	paddh $3, $15, $25
	psrlh $2, $2, 0x1
	psrlh $3, $3, 0x1
	lq $10, 0($14)
	lq $15, 16($14)
	paddh $2, $2, $10
	paddh $3, $3, $15
	pcgth $10, $2, $0
	psrlh $10, $10, 0xf
	paddh $10, $2, $10
	psrlh $2, $10, 0x1
	pcgth $10, $3, $0
	psrlh $10, $10, 0xf
	paddh $10, $3, $10
	psrlh $3, $10, 0x1
	sq $2, 0($14)
	sq $3, 16($14)
	addu $5, $5, $9
	addu $6, $6, $9
	bgtz $7, .L_rix_110_row
	addu $14, $14, $8
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $12, $11, $7
	bne $12, $0, .L_rix_110_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_110

	.align	3
	.globl	_ri0_110
	.ent	_ri0_110
_ri0_110:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	addiu $24, $0, 1
	addiu $12, $0, -1
	lw $3, 16($4)
	sll $2, $3, 0x1
.L_ri0_110_plane:
	lw $7, 8($4)
	addiu $11, $0, -1
.L_ri0_110_row:
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	mtsab $13, 0x0
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addi $7, $7, -1
	addu $5, $5, $3
	addu $6, $6, $3
	mtsab $24, 0x0
	qfsrv $10, $0, $8
	pextlb $8, $0, $10
	paddh $10, $9, $8
	paddh $10, $10, $25
	psrlh $10, $10, 0x1
	lq $8, 0($14)
	paddh $10, $10, $8
	pcgth $9, $10, $0
	psrlh $9, $9, 0xf
	paddh $10, $10, $9
	psrlh $10, $10, 0x1
	sq $10, 0($14)
	bgtz $7, .L_ri0_110_row
	addu $14, $14, $2
	addiu $5, $5, 320
	addiu $6, $6, 320
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_ri0_110_row
	daddu $11, $0, $0
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	bne $12, $0, .L_ri0_110_plane
	daddu $12, $0, $0
	jr $31
	nop
	.end	_ri0_110

	.align	3
	.globl	_rix_111
	.ent	_rix_111
_rix_111:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	psllh $25, $25, 0x1
	lw $5, 20($4)
	lw $6, 24($4)
	lw $7, 8($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $24, 16($4)
	addiu $12, $0, 1
	lq $8, 0($5)
	lq $9, 0($6)
	mtsab $13, 0x0
	qfsrv $10, $9, $8
	qfsrv $15, $8, $9
	pextlb $8, $0, $10
	pextub $9, $0, $10
	addiu $11, $0, -1
	mtsab $12, 0x0
	qfsrv $15, $15, $10
	pextlb $10, $0, $15
	pextub $15, $0, $15
	paddh $8, $8, $10
	beq $7, $0, .L_rix_111_row_tail
	paddh $9, $9, $15
.L_rix_111_row:
	addu $5, $5, $24
	addu $6, $6, $24
	lq $10, 0($5)
	lq $15, 0($6)
	mtsab $13, 0x0
	qfsrv $2, $15, $10
	qfsrv $3, $10, $15
	pextlb $10, $0, $2
	addi $7, $7, -1
	pextub $15, $0, $2
	mtsab $12, 0x0
	qfsrv $3, $3, $2
	pextlb $2, $0, $3
	pextub $3, $0, $3
	paddh $10, $10, $2
	paddh $15, $15, $3
	paddh $2, $8, $10
	paddh $3, $9, $15
	por $8, $10, $0
	por $9, $15, $0
	paddh $2, $2, $25
	paddh $3, $3, $25
	psrlh $2, $2, 0x2
	psrlh $3, $3, 0x2
	lq $10, 0($14)
	lq $15, 16($14)
	paddh $2, $2, $10
	paddh $3, $3, $15
	pcgth $10, $2, $0
	psrlh $10, $10, 0xf
	paddh $10, $2, $10
	psrlh $2, $10, 0x1
	pcgth $10, $3, $0
	psrlh $10, $10, 0xf
	paddh $10, $3, $10
	psrlh $3, $10, 0x1
	sq $2, 0($14)
	sll $10, $24, 0x1
	sq $3, 16($14)
	bgtz $7, .L_rix_111_row
	addu $14, $14, $10
.L_rix_111_row_tail:
	addiu $5, $5, 128
	addiu $6, $6, 128
	lw $7, 12($4)
	and $10, $11, $7
	bne $10, $0, .L_rix_111_row
	daddu $11, $0, $0
	jr $31
	nop
	.end	_rix_111

	.align	3
	.globl	_ri0_111
	.ent	_ri0_111
_ri0_111:
	pnor $25, $0, $0
	psrlh $25, $25, 0xf
	psllh $25, $25, 0x1
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	lw $13, 4($4)
	lw $12, 16($4)
	addiu $24, $0, 1
	addiu $11, $0, 1
.L_ri0_111_plane:
	lw $7, 8($4)
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	mtsab $13, 0x0
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addu $5, $5, $12
	ori $11, $11, 0x8000
	mtsab $24, 0x0
	qfsrv $10, $0, $8
	pextlb $8, $0, $10
	beq $7, $0, .L_ri0_111_row_tail
	paddh $15, $9, $8
.L_ri0_111_row:
	addu $6, $6, $12
	ld $8, 0($5)
	ld $9, 0($6)
	pcpyld $8, $9, $8
	mtsab $13, 0x0
	qfsrv $8, $8, $8
	pextlb $9, $0, $8
	addi $7, $7, -1
	addu $5, $5, $12
	mtsab $24, 0x0
	qfsrv $10, $0, $8
	pextlb $8, $0, $10
	paddh $10, $9, $8
	paddh $9, $10, $15
	por $15, $10, $0
	paddh $10, $9, $25
	psrlh $10, $10, 0x2
	lq $8, 0($14)
	paddh $10, $10, $8
	pcgth $9, $10, $0
	psrlh $9, $9, 0xf
	paddh $10, $10, $9
	sll $8, $12, 0x1
	psrlh $10, $10, 0x1
	sq $10, 0($14)
	bgtz $7, .L_ri0_111_row
	addu $14, $14, $8
.L_ri0_111_row_tail:
	psrah $10, $11, 0xf
	addiu $5, $5, 320
	lw $7, 12($4)
	addiu $6, $6, 320
	and $10, $10, $7
	bne $10, $0, .L_ri0_111_row
	andi $11, $11, 0x7fff
	lw $5, 20($4)
	lw $6, 24($4)
	lw $14, 0($4)
	addiu $5, $5, 64
	addiu $6, $6, 64
	addiu $14, $14, 128
	andi $10, $11, 0x1
	bne $10, $0, .L_ri0_111_plane
	andi $11, $11, 0xfffe
	jr $31
	nop
	.end	_ri0_111

	.align	3
/* Writes the macroblock at $a0 from the 384 predicted samples at $a1 and the differences at $a2,
   limited to 0..255. */
	.globl	_copyAddRefImage
	.ent	_copyAddRefImage
_copyAddRefImage:
	addiu $12, $0, 24
	lui	$10, %hi(.L_clamp_255)
	addiu	$10, $10, %lo(.L_clamp_255)
	lq $11, 0($10)
.L_copyAddRefImage_row:
	lq $8, 0($5)
	addi $12, $12, -1
	lq $13, 0($6)
	addiu $4, $4, 16
	lq $9, 16($5)
	paddh $8, $8, $13
	lq $2, 16($6)
	pminh $8, $8, $11
	paddh $9, $9, $2
	pmaxh $8, $8, $0
	pminh $9, $9, $11
	addiu $5, $5, 32
	pmaxh $9, $9, $0
	addiu $6, $6, 32
	ppacb $10, $9, $8
	bne $12, $0, .L_copyAddRefImage_row
	sq $10, -16($4)
	jr $31
	nop
	.end	_copyAddRefImage

	.align	3
/* Writes the macroblock at $a0 from the 384 samples at $a1, limited to 0..255. */
	.globl	_copyRefImage
	.ent	_copyRefImage
_copyRefImage:
	addiu $12, $0, 24
	lui	$10, %hi(.L_clamp_255)
	addiu	$10, $10, %lo(.L_clamp_255)
	lq $11, 0($10)
.L_copyRefImage_row:
	lq $8, 0($5)
	addi $12, $12, -1
	pminh $8, $8, $11
	lq $9, 16($5)
	pmaxh $8, $8, $0
	pminh $9, $9, $11
	addiu $5, $5, 32
	pmaxh $9, $9, $0
	addiu $4, $4, 16
	ppacb $10, $9, $8
	bne $12, $0, .L_copyRefImage_row
	sq $10, -16($4)
	nop
	nop
	/* The program runs through the constant: as an instruction each word is a shift into $0. */
.L_clamp_255:
	.word	0x00ff00ff
	.word	0x00ff00ff
	.word	0x00ff00ff
	.word	0x00ff00ff
	jr $31
	nop
	.end	_copyRefImage
