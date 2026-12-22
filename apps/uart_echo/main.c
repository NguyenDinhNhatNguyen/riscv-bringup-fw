/* Board check of UART RX: echoes what you type, ends on 'q'. Needs a person at the terminal,
 * so it is not part of automatic runs (no RX in simulation: it gives up after a while). */
#include "test.h"

int main(void)
{
    TEST_BEGIN("uart_echo");
    bsp_puts("type characters, 'q' to finish\n");
    int got = 0;
    for (unsigned long idle = 0; idle < 2000000ul; idle++) {
        int c = uart_getc();
        if (c < 0) continue;
        idle = 0;
        if (c == 'q') break;
        uart_putc((char)c);
        got++;
    }
    bsp_puts("\n");
    if (got) CHECK(got > 0, "received and echoed characters");
    else SKIP("no input before timeout");
    return TEST_END();
}
