/* Reset and trap entry for RV32 and RV64.
 * Vector table in vectored mode (mtvec = __vectors | 1): every entry jumps to trap_entry,
 * which saves the caller-saved registers and calls trap_handler(mcause, mepc) in C. */
#if __riscv_xlen == 64
#define REG_S sd
#define REG_L ld
#define REGB  8
#else
#define REG_S sw
#define REG_L lw
#define REGB  4
#endif

    .section .vectors, "ax"
    .option push
    .option norvc           /* each entry must be one 4-byte jump */
    .globl __vectors
__vectors:
    .rept 32
    j trap_entry
    .endr
    .option pop

    .section .text.start, "ax"
    .globl _start
_start:
    .option push
    .option norelax
    la   gp, __global_pointer$
    .option pop
    la   sp, __stack_top
    la   t0, __vectors
    ori  t0, t0, 1
    csrw mtvec, t0
    la   t0, __bss_start
    la   t1, __bss_end
1:  bgeu t0, t1, 2f
    sw   zero, 0(t0)
    addi t0, t0, 4
    j    1b
2:  call main
    call bsp_exit           /* exit code = main's return value in a0 */
3:  wfi
    j    3b

    .text
    .align 2
trap_entry:
    addi sp, sp, -16*REGB
    REG_S ra,  0*REGB(sp)
    REG_S t0,  1*REGB(sp)
    REG_S t1,  2*REGB(sp)
    REG_S t2,  3*REGB(sp)
    REG_S a0,  4*REGB(sp)
    REG_S a1,  5*REGB(sp)
    REG_S a2,  6*REGB(sp)
    REG_S a3,  7*REGB(sp)
    REG_S a4,  8*REGB(sp)
    REG_S a5,  9*REGB(sp)
    REG_S a6, 10*REGB(sp)
    REG_S a7, 11*REGB(sp)
    REG_S t3, 12*REGB(sp)
    REG_S t4, 13*REGB(sp)
    REG_S t5, 14*REGB(sp)
    REG_S t6, 15*REGB(sp)
    csrr a0, mcause
    csrr a1, mepc
    call trap_handler
    REG_L ra,  0*REGB(sp)
    REG_L t0,  1*REGB(sp)
    REG_L t1,  2*REGB(sp)
    REG_L t2,  3*REGB(sp)
    REG_L a0,  4*REGB(sp)
    REG_L a1,  5*REGB(sp)
    REG_L a2,  6*REGB(sp)
    REG_L a3,  7*REGB(sp)
    REG_L a4,  8*REGB(sp)
    REG_L a5,  9*REGB(sp)
    REG_L a6, 10*REGB(sp)
    REG_L a7, 11*REGB(sp)
    REG_L t3, 12*REGB(sp)
    REG_L t4, 13*REGB(sp)
    REG_L t5, 14*REGB(sp)
    REG_L t6, 15*REGB(sp)
    addi sp, sp, 16*REGB
    mret
