/* Test protocol. Every app prints the same lines, so tools/run.py can read any log:
 *   TEST <name> BEGIN target=<target>
 *   CHECK <n> PASS <what>                 or   CHECK <n> FAIL <what> (<file>:<line>)
 *   CHECK <n> SKIP <why>
 *   TEST <name> RESULT PASS <passed>/<total>     (FAIL when any check failed)
 * TEST_END() returns the exit code from main: 0 pass, 1 fail.
 */
#ifndef TEST_H
#define TEST_H
#include "bsp.h"

static const char *test_name_;
static int test_n_, test_pass_, test_fail_;

#define TEST_BEGIN(name) do { \
        test_name_ = (name); test_n_ = test_pass_ = test_fail_ = 0; \
        bsp_printf("TEST %s BEGIN target=%s\n", test_name_, TARGET_NAME); \
    } while (0)

#define CHECK(cond, what) do { \
        test_n_++; \
        if (cond) { test_pass_++; bsp_printf("CHECK %d PASS %s\n", test_n_, (what)); } \
        else { test_fail_++; bsp_printf("CHECK %d FAIL %s (%s:%d)\n", test_n_, (what), __FILE__, __LINE__); } \
    } while (0)

#define CHECK_EQ(got, exp, what) do { \
        unsigned long long g_ = (unsigned long long)(got), e_ = (unsigned long long)(exp); \
        CHECK(g_ == e_, (what)); \
        if (g_ != e_) bsp_printf("      got 0x%llx expected 0x%llx\n", g_, e_); \
    } while (0)

#define SKIP(why) do { test_n_++; bsp_printf("CHECK %d SKIP %s\n", test_n_, (why)); } while (0)

#define TEST_END() ( \
        bsp_printf("TEST %s RESULT %s %d/%d\n", test_name_, \
                   test_fail_ ? "FAIL" : "PASS", test_pass_, test_pass_ + test_fail_), \
        test_fail_ ? 1 : 0)

#endif
