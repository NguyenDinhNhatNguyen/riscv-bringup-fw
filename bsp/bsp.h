/* Board support for every target: MMIO access, console, exit, traps. */
#ifndef BSP_H
#define BSP_H
#include <stdint.h>
#include <stdarg.h>
#include "target.h"

static inline void     mmio_w32(uintptr_t a, uint32_t v) { *(volatile uint32_t *)a = v; }
static inline uint32_t mmio_r32(uintptr_t a)             { return *(volatile uint32_t *)a; }

void uart_putc(char c);
int  uart_getc(void);                 /* -1 when no byte is waiting */
void bsp_puts(const char *s);
int  bsp_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int  bsp_vsnprintf(char *buf, unsigned size, const char *fmt, va_list ap);
int  bsp_snprintf(char *buf, unsigned size, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

/* End the program: simulation exits with code, a board waits here. */
void bsp_exit(int code) __attribute__((noreturn));

/* Called for every trap. Override irq_timer() to handle the machine timer interrupt;
 * any other trap prints mcause/mepc and ends the run with a failure. */
void trap_handler(uintptr_t mcause, uintptr_t mepc);
void irq_timer(void);

#if HAS_MTIMER
uint64_t mtime_read(void);
void     mtimecmp_write(uint64_t v);
#endif

#endif
