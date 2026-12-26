/* The entry of the program. It clears .bss, asks the kernel for a stack and a heap, and calls
 * main. When main returns, the program exits with its result.
 *
 * Empirical non-compiler invariants verified directly in PAPX_902.03 (0x00200000..0x002000c0):
 * - Hand-written Sony PS2 CRT0 startup: 16-byte quadword clear loop (`sq zero, (v0)`) before
 *   loop test, raw EE kernel syscalls (SetupThread=60, SetupHeap=61, ExitThread=35) via v1,
 *   and direct `gp`/`sp` setup. */

#include <regdef.h>

#define SYS_EXIT_THREAD     35
#define SYS_SETUP_THREAD    60
#define SYS_SETUP_HEAP      61

    .set noat
    .set noreorder
    .global ENTRYPOINT
    .global _start
    .text
    nop
    nop

    .ent _start
_start:
ENTRYPOINT:
    /* Clear the memory from _fbss to _end, 16 bytes at a time. */
    lui     v0, %hi(_fbss)
    lui     v1, %hi(_end)
    addiu   v0, v0, %lo(_fbss)
    addiu   v1, v1, %lo(_end)
1:
    nop
    nop
    sq      zero, (v0)
    sltu    $at, v0, v1
    nop
    bne     $at, zero, 1b
    addiu   v0, v0, 16

    /* SetupThread(gp, stack, stack size, arguments, return address) returns the stack pointer. */
    lui     a0, %hi(_gp)
    lui     a1, %hi(_stack)
    lui     a2, %hi(_stack_size)
    lui     a3, %hi(_args)
    lui     t0, %hi(_root)
    addiu   a0, a0, %lo(_gp)
    addiu   a1, a1, %lo(_stack)
    addiu   a2, a2, %lo(_stack_size)
    addiu   a3, a3, %lo(_args)
    addiu   t0, t0, %lo(_root)
    move    gp, a0
    addiu   v1, zero, SYS_SETUP_THREAD
    syscall
    move    sp, v0

    /* SetupHeap(start, size). */
    lui     a0, %hi(_end)
    lui     a1, %hi(_heap_size)
    addiu   a0, a0, %lo(_end)
    addiu   a1, a1, %lo(_heap_size)
    addiu   v1, zero, SYS_SETUP_HEAP
    syscall

    jal     FlushCache
    move    a0, zero

    /* main(argc, argv), as the kernel left them in _args. */
    ei
    lui     v0, %hi(_args)
    addiu   v0, v0, %lo(_args)
    lw      a0, (v0)
    jal     main
    addiu   a1, v0, 4

    j       Exit
    move    a0, v0
    .end _start

    .align 3
    .global _exit
    .ent _exit
_exit:
    j       Exit
    move    a0, zero
    .end _exit

    .align 3
    /* Where the first thread returns to: ExitThread(). */
    .ent _root
_root:
    addiu   v1, zero, SYS_EXIT_THREAD
    syscall
    .end _root

    .bss
    .align 6
/* argc, 16 pointers and their text. */
    .global _args
_args:
    .space 256 + 16 * 4 + 1 * 4
