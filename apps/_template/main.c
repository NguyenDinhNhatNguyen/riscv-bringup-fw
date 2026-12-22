/* __NAME__: describe what this app checks and which spec section it follows. */
#include "test.h"

int main(void)
{
    TEST_BEGIN("__NAME__");
    /* Example:
     *   mmio_w32(REG_ADDR, 0x1);
     *   CHECK_EQ(mmio_r32(REG_ADDR), 0x1, "register keeps the written value");
     */
    SKIP("not written yet");
    return TEST_END();
}
