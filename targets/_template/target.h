/* Copy targets/_template to targets/<name>/ and fill every TBD from your SoC spec.
 * For a SoC whose addresses you cannot publish, #include its generated header from its own
 * repository (add -I<path> to TARGET_CFLAGS) instead of writing numbers here. */
#ifndef TARGET_H
#define TARGET_H

#define TARGET_NAME   "TBD"
#define RAM_BASE      TBD   /* code + data + stack */
#define RAM_SIZE      TBD
#define CPU_HZ        TBD

/* Pick one UART register layout the BSP knows, or add yours in bsp/bsp.c. */
#define UART_KIND_KIT 1     /* or UART_KIND_PL011 */
#define UART_BASE     TBD

#define HAS_MTIMER    0     /* 1: also define MTIME_ADDR and MTIMECMP_ADDR */
/* #define SIM_EXIT_ADDR TBD   optional: write ends a simulation */

#endif
