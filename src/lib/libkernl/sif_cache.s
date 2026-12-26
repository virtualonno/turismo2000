/* Writes the lines of the data cache that hold the $a1 bytes from $a0 back to memory and drops
   them: first as many as exceed a multiple of eight, then eight in each pass. */

	.text
	.set	noreorder
	.set	noat
	.set	nomacro

	.globl	sceSifWriteBackDCache
	.ent	sceSifWriteBackDCache
sceSifWriteBackDCache:
	lui $25, 0xffff
	ori $25, $25, 0xffc0
	blez $5, .L_writeback_return
	addu $10, $4, $5
	and $8, $4, $25
	addiu $10, $10, -1
	and $9, $10, $25
	subu $10, $9, $8
	srl $11, $10, 0x6
	addiu $11, $11, 1
	andi $9, $11, 0x7
	beq $9, $0, .L_test_cache_blocks
	srl $10, $11, 0x3
.L_write_remainder:
	sync
	cache 0x18, 0($8)
	sync
	addiu $9, $9, -1
	nop
	bgtz $9, .L_write_remainder
	addiu $8, $8, 64
.L_test_cache_blocks:
	beq $10, $0, .L_writeback_return
.L_write_eight_lines:
	addiu $10, $10, -1
	sync
	cache 0x18, 0($8)
	sync
	cache 0x18, 64($8)
	sync
	cache 0x18, 128($8)
	sync
	cache 0x18, 192($8)
	sync
	cache 0x18, 256($8)
	sync
	cache 0x18, 320($8)
	sync
	cache 0x18, 384($8)
	sync
	cache 0x18, 448($8)
	sync
	bgtz $10, .L_write_eight_lines
	addiu $8, $8, 512
.L_writeback_return:
	jr $31
	nop
	jr $31
	.end	sceSifWriteBackDCache
