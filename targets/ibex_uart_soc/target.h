/* Target: fpga-proto-kit examples/ibex_uart_soc (memory map in its soc_periph.sv). */
#ifndef TARGET_H
#define TARGET_H

#define TARGET_NAME   "ibex_uart_soc"
#define RAM_BASE      0x00000000
#define RAM_SIZE      0x00010000  /* 64 KiB */
#define CPU_HZ        50000000u   /* matches FREQ=50 of the FPGA build */

#define UART_KIND_KIT 1
#define UART_BASE     0x10000000u
#define LED_ADDR      0x10001000u

#define HAS_MTIMER    1
#define MTIME_ADDR    0x10002000u
#define MTIMECMP_ADDR 0x10002008u

/* Write here to end a simulation run with an exit code; ignored on the board. */
#define SIM_EXIT_ADDR 0x10003000u

#endif
