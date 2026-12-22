/* Machine timer interrupt: program MTIMECMP, enable MTIE and MIE, count interrupts. */
#include "test.h"

static volatile int ticks;

#if HAS_MTIMER
#define PERIOD 2000u    /* timer ticks between interrupts */

void irq_timer(void)
{
    ticks++;
    mtimecmp_write(mtime_read() + PERIOD);
}
#endif

int main(void)
{
    TEST_BEGIN("timer_irq");
#if HAS_MTIMER
    uint64_t t0 = mtime_read();
    uint64_t t1 = mtime_read();
    CHECK(t1 > t0, "MTIME counts");

    mtimecmp_write(mtime_read() + PERIOD);
    __asm__ volatile("csrs mie, %0" :: "r"(1u << 7));      /* MTIE */
    __asm__ volatile("csrs mstatus, %0" :: "r"(1u << 3));  /* MIE */
    uint64_t end = mtime_read() + 10u * PERIOD + PERIOD / 2;
    while (mtime_read() < end) { }
    __asm__ volatile("csrc mstatus, %0" :: "r"(1u << 3));
    bsp_printf("ticks=%d\n", ticks);
    CHECK(ticks >= 9 && ticks <= 11, "about 10 interrupts in 10 periods");
#else
    SKIP("target has no machine timer (HAS_MTIMER = 0)");
#endif
    return TEST_END();
}
