#include <setjmp.h>
#include <stdio.h>
#include <string.h>

static jmp_buf runner;
static int passed = 0;
static int failed = 0;

#define REQUIRE(condition) \
    do { \
        if (!(condition)) { \
            printf("  line %d: %s\n", __LINE__, #condition); \
            longjmp(runner, 1); \
        } \
    } while (0)

static void run(const char *name, void (*test)(void))
{
    if (setjmp(runner) == 0) {
        test();
        passed++;
        printf("%s: passed\n", name);
    } else {
        failed++;
        printf("%s: failed\n", name);
    }
}

#line 100
static void test_add(void)
{
    REQUIRE(1 + 1 == 2);
    REQUIRE(2 + 2 == 4);
}

static void test_divide(void)
{
    REQUIRE(6 / 2 == 3);
    REQUIRE(7 / 2 == 4);
    printf("  this line must not appear\n");
}

static void test_length(void)
{
    REQUIRE(strlen("rain") == 4);
}

int main(void)
{
    run("add", test_add);
    run("divide", test_divide);
    run("length", test_length);
    printf("%d passed, %d failed\n", passed, failed);
    return failed > 0;
}
