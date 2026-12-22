/* First app on a new target: console, stack, .data/.bss start-up, printf, multiply and divide. */
#include "test.h"

static volatile int counter = 7; /* .data: checks the image load (volatile keeps it in RAM) */
static volatile int zeroed;      /* .bss: checks start-up clears it */

int main(void)
{
    TEST_BEGIN("hello");
    bsp_printf("Hello from %s\n", TARGET_NAME);

    CHECK_EQ(counter, 7, ".data initialised");
    CHECK_EQ(zeroed, 0, ".bss cleared");

    volatile int a = 1234, b = -56;
    CHECK_EQ(a * b, -69104, "signed multiply");
    CHECK_EQ(a / 7, 176, "divide");

    char buf[32];
    bsp_snprintf(buf, sizeof buf, "%d|%05u|%x|%s", -42, 17u, 0xBEEFu, "ok");
    int same = 1;
    const char *exp = "-42|00017|beef|ok";
    for (int i = 0; exp[i] || buf[i]; i++) same &= buf[i] == exp[i];
    CHECK(same, "printf formatting");

#ifdef LED_ADDR
    mmio_w32(LED_ADDR, 0x5);
    CHECK_EQ(mmio_r32(LED_ADDR) & 0xF, 0x5, "LED register");
#endif
    return TEST_END();
}
