#include "bsp.h"

/* ---------------- UART register layouts ---------------- */
#if defined(UART_KIND_KIT)
/* fpga-proto-kit soc_periph: +0 TX, +4 STATUS (bit0 TX_BUSY, bit1 RX_VALID), +8 RX */
void uart_putc(char c)
{
    while (mmio_r32(UART_BASE + 4) & 1u) { }
    mmio_w32(UART_BASE, (uint8_t)c);
}
int uart_getc(void)
{
    return (mmio_r32(UART_BASE + 4) & 2u) ? (int)(mmio_r32(UART_BASE + 8) & 0xFF) : -1;
}
#elif defined(UART_KIND_PL011)
/* ARM PL011: DR at 0x000, FR at 0x018 (TXFF bit 5, RXFE bit 4) */
void uart_putc(char c)
{
    while (mmio_r32(UART_BASE + 0x18) & (1u << 5)) { }
    mmio_w32(UART_BASE, (uint8_t)c);
}
int uart_getc(void)
{
    return (mmio_r32(UART_BASE + 0x18) & (1u << 4)) ? -1 : (int)(mmio_r32(UART_BASE) & 0xFF);
}
#else
#error "target.h must define one UART_KIND_*"
#endif

void bsp_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s++);
    }
}

/* ---------------- small printf: %d %u %x %X %s %c %p %%, width and 0 flag, l/ll ---------------- */
typedef struct { char *buf; unsigned size, len; } out_t;

static void out_c(out_t *o, char c)
{
    if (o->len + 1 < o->size) o->buf[o->len] = c;
    o->len++;
}

static void out_num(out_t *o, unsigned long long v, unsigned base, int neg, int width, char pad, int upper)
{
    char tmp[24];
    int n = 0;
    const char *dig = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    do { tmp[n++] = dig[v % base]; v /= base; } while (v);
    if (neg) {
        if (pad == '0') { out_c(o, '-'); width--; }
        else tmp[n++] = '-';
    }
    while (width-- > n) out_c(o, pad);
    while (n) out_c(o, tmp[--n]);
}

int bsp_vsnprintf(char *buf, unsigned size, const char *fmt, va_list ap)
{
    out_t o = { buf, size, 0 };
    for (; *fmt; fmt++) {
        if (*fmt != '%') { out_c(&o, *fmt); continue; }
        fmt++;
        char pad = ' ';
        int width = 0, lng = 0;
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        while (*fmt == 'l') { lng++; fmt++; }
        switch (*fmt) {
        case 'd': {
            long long v = lng >= 2 ? va_arg(ap, long long) : lng ? va_arg(ap, long) : va_arg(ap, int);
            out_num(&o, v < 0 ? -(unsigned long long)v : (unsigned long long)v, 10, v < 0, width, pad, 0);
            break;
        }
        case 'u': case 'x': case 'X': {
            unsigned long long v = lng >= 2 ? va_arg(ap, unsigned long long)
                                 : lng ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
            out_num(&o, v, *fmt == 'u' ? 10 : 16, 0, width, pad, *fmt == 'X');
            break;
        }
        case 'p':
            out_c(&o, '0'); out_c(&o, 'x');
            out_num(&o, (uintptr_t)va_arg(ap, void *), 16, 0, 2 * (int)sizeof(void *), '0', 0);
            break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            int n = 0;
            while (s[n]) n++;
            while (width-- > n) out_c(&o, ' ');
            while (*s) out_c(&o, *s++);
            break;
        }
        case 'c': out_c(&o, (char)va_arg(ap, int)); break;
        case '%': out_c(&o, '%'); break;
        case '\0': fmt--; break;
        default: out_c(&o, '%'); out_c(&o, *fmt); break;
        }
    }
    if (size) buf[o.len < size ? o.len : size - 1] = '\0';
    return (int)o.len;
}

int bsp_snprintf(char *buf, unsigned size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = bsp_vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

int bsp_printf(const char *fmt, ...)
{
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    int n = bsp_vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    bsp_puts(buf);
    return n;
}

/* ---------------- exit and traps ---------------- */
void bsp_exit(int code)
{
    bsp_printf("EXIT %d\n", code);
#ifdef SIM_EXIT_ADDR
    mmio_w32(SIM_EXIT_ADDR, (uint32_t)code);
#endif
    for (;;) __asm__ volatile("wfi");
}

__attribute__((weak)) void irq_timer(void)
{
    bsp_puts("unexpected timer interrupt\n");
    bsp_exit(98);
}

void trap_handler(uintptr_t mcause, uintptr_t mepc)
{
    const uintptr_t irq = (uintptr_t)1 << (sizeof(uintptr_t) * 8 - 1);
    if (mcause == (irq | 7)) {
        irq_timer();
        return;
    }
    bsp_printf("TRAP mcause=%lx mepc=%lx\n", (unsigned long)mcause, (unsigned long)mepc);
    bsp_exit(99);
}

#if HAS_MTIMER
uint64_t mtime_read(void)
{
    uint32_t hi, lo;
    do {
        hi = mmio_r32(MTIME_ADDR + 4);
        lo = mmio_r32(MTIME_ADDR);
    } while (hi != mmio_r32(MTIME_ADDR + 4));
    return ((uint64_t)hi << 32) | lo;
}

void mtimecmp_write(uint64_t v)
{
    mmio_w32(MTIMECMP_ADDR + 4, 0xFFFFFFFFu);  /* no false match while the halves change */
    mmio_w32(MTIMECMP_ADDR, (uint32_t)v);
    mmio_w32(MTIMECMP_ADDR + 4, (uint32_t)(v >> 32));
}
#endif
