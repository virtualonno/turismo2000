/* The four routines for VU0, which pglInit uploads.
 *
 *   0x000  Multiplies the matrix in vf28 to vf31 by the one in vf1 to vf4.
 *   0x090  Mirrors the direction from the eye (vf23) to a vertex (vf1) at the normal (vf2), turns it
 *          with vf20 to vf22 and gives it the length 1. Three vertices are in work at a time: the
 *          caller squares vf3 into vf4 between two calls and finds the result of the vertex two calls
 *          back in vf7.
 *   0x108  The arc tangent of vf1x, in vf4x: a polynomial in (x - 1) / (x + 1) with eight terms, plus
 *          pi / 4.
 *   0x120  The same for vf2x / vf1x.
 *
 * pglu_vu0.S calls the first two. Nothing calls the others.
 *
 * Section: .rdata (0x002B1900..0x002B1AE8, 488 bytes)
 */

	.section .rdata,"aw",@progbits
	.p2align 4
	.globl	gVu0Microcode
	.type	gVu0Microcode,@object
	.size	gVu0Microcode,488
gVu0Microcode:
	/* 0x000: matrix product */
	.word	0x80000035, 0x01e1e1bc	/* +0x000: mulax.xyzw ACC, vf28, vf1x         | nop */
	.word	0x80000035, 0x01e1e8bd	/* +0x008: madday.xyzw ACC, vf29, vf1y        | nop */
	.word	0x80000035, 0x01e1f0be	/* +0x010: maddaz.xyzw ACC, vf30, vf1z        | nop */
	.word	0x80000035, 0x01e1f84b	/* +0x018: maddw.xyzw vf1, vf31, vf1w         | nop */
	.word	0x80000035, 0x01e2e1bc	/* +0x020: mulax.xyzw ACC, vf28, vf2x         | nop */
	.word	0x80000035, 0x01e2e8bd	/* +0x028: madday.xyzw ACC, vf29, vf2y        | nop */
	.word	0x80000035, 0x01e2f0be	/* +0x030: maddaz.xyzw ACC, vf30, vf2z        | nop */
	.word	0x80000035, 0x01e2f88b	/* +0x038: maddw.xyzw vf2, vf31, vf2w         | nop */
	.word	0x80000035, 0x01e3e1bc	/* +0x040: mulax.xyzw ACC, vf28, vf3x         | nop */
	.word	0x80000035, 0x01e3e8bd	/* +0x048: madday.xyzw ACC, vf29, vf3y        | nop */
	.word	0x80000035, 0x01e3f0be	/* +0x050: maddaz.xyzw ACC, vf30, vf3z        | nop */
	.word	0x80000035, 0x01e3f8cb	/* +0x058: maddw.xyzw vf3, vf31, vf3w         | nop */
	.word	0x80000035, 0x01e4e1bc	/* +0x060: mulax.xyzw ACC, vf28, vf4x         | nop */
	.word	0x81fc0b3c, 0x01e4e8bd	/* +0x068: madday.xyzw ACC, vf29, vf4y        | move.xyzw vf28, vf1 */
	.word	0x81fd133c, 0x01e4f0be	/* +0x070: maddaz.xyzw ACC, vf30, vf4z        | move.xyzw vf29, vf2 */
	.word	0x81fe1b3c, 0x01e4ffcb	/* +0x078: maddw.xyzw vf31, vf31, vf4w        | move.xyzw vf30, vf3 */
	.word	0x80000035, 0x400002ff	/* +0x080: [E] nop                            | nop */
	.word	0x80000035, 0x000002ff	/* +0x088: nop                                | nop */
	/* 0x090: reflected direction */
	.word	0x806603be, 0x01f7086c	/* +0x090: sub.xyzw vf1, vf1, vf23            | rsqrt Q, vf0w, vf6x */
	.word	0x81e72b3c, 0x01e3a1bc	/* +0x098: mulax.xyzw ACC, vf20, vf3x         | move.xyzw vf7, vf5 */
	.word	0x80000035, 0x01e3a8bd	/* +0x0a0: madday.xyzw ACC, vf21, vf3y        | nop */
	.word	0x80000035, 0x01e3b14a	/* +0x0a8: maddz.xyzw vf5, vf22, vf3z         | nop */
	.word	0x80000035, 0x01e20abe	/* +0x0b0: mula.xyzw ACC, vf1, vf2            | nop */
	.word	0x80000035, 0x01e20a29	/* +0x0b8: madd.xyzw vf8, vf1, vf2            | nop */
	.word	0x80000035, 0x01e42181	/* +0x0c0: addy.xyzw vf6, vf4, vf4y           | nop */
	.word	0x80000035, 0x01e009bf	/* +0x0c8: mulaw.xyzw ACC, vf1, vf0w          | nop */
	.word	0x80000035, 0x01e810fc	/* +0x0d0: msubax.xyzw ACC, vf2, vf8x         | nop */
	.word	0x80000035, 0x01e810fd	/* +0x0d8: msubay.xyzw ACC, vf2, vf8y         | nop */
	.word	0x80000035, 0x01e810ce	/* +0x0e0: msubz.xyzw vf3, vf2, vf8z          | nop */
	.word	0x800003bf, 0x01e43182	/* +0x0e8: addz.xyzw vf6, vf6, vf4z           | waitq */
	.word	0x80000035, 0x01e039dc	/* +0x0f0: mulq.xyzw vf7, vf7, Q              | nop */
	.word	0x80000035, 0x400002ff	/* +0x0f8: [E] nop                            | nop */
	.word	0x80000035, 0x000002ff	/* +0x100: nop                                | nop */
	/* 0x108: arc tangent */
	.word	0x3f800000, 0x800002ff	/* +0x108: [I] nop                            | loi 1f (0x3f800000) */
	.word	0x40000003, 0x01e00962	/* +0x110: addi.xyzw vf5, vf1, I              | b +0x18 */
	.word	0x80000035, 0x01e009a6	/* +0x118: subi.xyzw vf6, vf1, I              | nop */
	.word	0x80000035, 0x01e11168	/* +0x120: add.xyzw vf5, vf2, vf1             | nop */
	.word	0x80000035, 0x01e111ac	/* +0x128: sub.xyzw vf6, vf2, vf1             | nop */
	.word	0x800533bc, 0x000002ff	/* +0x130: nop                                | div Q, vf6x, vf5x */
	.word	0x3f800000, 0x800002ff	/* +0x138: [I] nop                            | loi 1f (0x3f800000) */
	.word	0x800003bf, 0x01e00222	/* +0x140: addi.xyzw vf8, vf0, I              | waitq */
	.word	0x80000035, 0x01e00060	/* +0x148: addq.xyzw vf1, vf0, Q              | nop */
	.word	0x3f7ffff5, 0x81e109ea	/* +0x150: [I] mul.xyzw vf7, vf1, vf1         | loi 0.99999934f (0x3f7ffff5) */
	.word	0x80000035, 0x01e009fe	/* +0x158: mulai.xyzw ACC, vf1, I             | nop */
	.word	0x80000035, 0x01e1396a	/* +0x160: mul.xyzw vf5, vf7, vf1             | nop */
	.word	0xbeaaa61c, 0x81e729aa	/* +0x168: [I] mul.xyzw vf6, vf5, vf7         | loi -0.33329856f (0xbeaaa61c) */
	.word	0x80000035, 0x01e02a3f	/* +0x170: maddai.xyzw ACC, vf5, I            | nop */
	.word	0x3e4c40a6, 0x81e7316a	/* +0x178: [I] mul.xyzw vf5, vf6, vf7         | loi 0.19946536f (0x3e4c40a6) */
	.word	0x80000035, 0x01e0323f	/* +0x180: maddai.xyzw ACC, vf6, I            | nop */
	.word	0xbe0e6c63, 0x81e729aa	/* +0x188: [I] mul.xyzw vf6, vf5, vf7         | loi -0.13908534f (0xbe0e6c63) */
	.word	0x80000035, 0x01e02a3f	/* +0x190: maddai.xyzw ACC, vf5, I            | nop */
	.word	0x3dc577df, 0x81e7316a	/* +0x198: [I] mul.xyzw vf5, vf6, vf7         | loi 0.096420042f (0x3dc577df) */
	.word	0x80000035, 0x01e0323f	/* +0x1a0: maddai.xyzw ACC, vf6, I            | nop */
	.word	0xbd6501c4, 0x81e729aa	/* +0x1a8: [I] mul.xyzw vf6, vf5, vf7         | loi -0.055909887f (0xbd6501c4) */
	.word	0x80000035, 0x01e02a3f	/* +0x1b0: maddai.xyzw ACC, vf5, I            | nop */
	.word	0x3cb31652, 0x81e7316a	/* +0x1b8: [I] mul.xyzw vf5, vf6, vf7         | loi 0.021861229f (0x3cb31652) */
	.word	0x3f490fdb, 0x81e0323f	/* +0x1c0: [I] maddai.xyzw ACC, vf6, I        | loi 0.78539819f (0x3f490fdb) */
	.word	0xbb84d7e7, 0x81e0423f	/* +0x1c8: [I] maddai.xyzw ACC, vf8, I        | loi -0.0040540579f (0xbb84d7e7) */
	.word	0x80000035, 0x01e02923	/* +0x1d0: maddi.xyzw vf4, vf5, I             | nop */
	.word	0x80000035, 0x400002ff	/* +0x1d8: [E] nop                            | nop */
	.word	0x80000035, 0x000002ff	/* +0x1e0: nop                                | nop */
