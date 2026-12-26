/* The entry of the program. It clears .bss, asks the kernel for a stack and a heap, and calls
 * main. When main returns, the program exits with its result. */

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
    lui     $2, %hi(_fbss)
    lui     $3, %hi(_end)
    addiu   $2, $2, %lo(_fbss)
    addiu   $3, $3, %lo(_end)
1:
    nop
    nop
    sq      $0, ($2)
    sltu    $1, $2, $3
    nop
    bne     $1, $0, 1b
    addiu   $2, $2, 16

    /* SetupThread(gp, stack, stack size, arguments, return address) returns the stack pointer. */
    lui     $4, %hi(_gp)
    lui     $5, %hi(_stack)
    lui     $6, %hi(_stack_size)
    lui     $7, %hi(_args)
    lui     $8, %hi(_root)
    addiu   $4, $4, %lo(_gp)
    addiu   $5, $5, %lo(_stack)
    addiu   $6, $6, %lo(_stack_size)
    addiu   $7, $7, %lo(_args)
    addiu   $8, $8, %lo(_root)
    move    $28, $4
    addiu   $3, $0, 60
    syscall
    move    $29, $2

    /* SetupHeap(start, size). */
    lui     $4, %hi(_end)
    lui     $5, %hi(_heap_size)
    addiu   $4, $4, %lo(_end)
    addiu   $5, $5, %lo(_heap_size)
    addiu   $3, $0, 61
    syscall

    jal     FlushCache
    move    $4, $0

    /* main(argc, argv), as the kernel left them in _args. */
    ei
    lui     $2, %hi(_args)
    addiu   $2, $2, %lo(_args)
    lw      $4, ($2)
    jal     main
    addiu   $5, $2, 4

    j       Exit
    move    $4, $2
    .end _start

    .align 3
    .global _exit
    .ent _exit
_exit:
    j       Exit
    move    $4, $0
    .end _exit

    .align 3
    /* Where the first thread returns to: ExitThread(). */
    .ent _root
_root:
    addiu   $3, $0, 35
    syscall
    .end _root

    .bss
    .align 6
/* argc, 16 pointers and their text. */
_args:
    .space 256 + 16 * 4 + 1 * 4
