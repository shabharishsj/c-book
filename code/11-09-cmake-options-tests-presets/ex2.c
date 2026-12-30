#include <stdio.h>
#include <string.h>

struct test {
    const char *name;
    int (*run)(void);
};

static int test_length(void)
{
    return strlen("four") == 4 ? 0 : 1;
}

static int test_order(void)
{
    return strcmp("Zebra", "apple") > 0 ? 0 : 1;    /* wrong on purpose */
}

static int test_search(void)
{
    return strchr("tank", 'x') == NULL ? 0 : 1;
}

static int run_all(const struct test *tests, int count)
{
    int failures = 0;

    for (int i = 0; i < count; i++) {
        int result = tests[i].run();

        printf("%d/%d %s: %s\n", i + 1, count, tests[i].name,
               result == 0 ? "Passed" : "Failed");
        if (result != 0) {
            failures++;
        }
    }
    if (count > 0) {
        printf("%d%% tests passed, %d tests failed out of %d\n",
               (count - failures) * 100 / count, failures, count);
    }
    return failures;
}

int main(void)
{
    static const struct test tests[] = {
        {"length", test_length},
        {"order", test_order},
        {"search", test_search},
    };
    int failures = run_all(tests, 3);

    printf("exit status %d\n", failures == 0 ? 0 : 8);
    return 0;
}
